import sqlite3
import subprocess
import sys
import tempfile
import unittest
from contextlib import closing
from pathlib import Path

from biblioteca.application import Event, Events, Library
from biblioteca.domain import Book, Error, RuleViolation
from biblioteca.sqlite_store import SQLiteStore, StorageError


class LibraryTest(unittest.TestCase):
    def setUp(self):
        connection = sqlite3.connect(":memory:")
        self.addCleanup(connection.close)
        self.store = SQLiteStore(connection)
        self.observed = []
        self.library = Library(self.store.transaction, Events(self.observed.append))
        for code in range(1, 6):
            self.library.register_client(code, f"Leitor {code}")
        self.library.register_book(Book(10, "Livro", 1))

    def test_fifo_and_stock(self):
        self.library.loan(1, 10)
        self.library.reserve(2, 10)
        self.library.reserve(3, 10)
        self.library.return_book(1, 10)
        self.assertEqual(self.observed[-1], Event("devolucao", 1, 10, 2))
        with self.assertRaisesRegex(RuleViolation, Error.PRIORITY):
            self.library.loan(3, 10)
        self.library.loan(2, 10)
        self.assertEqual(self.store.books(), [(10, "Livro", 0)])
        self.assertEqual(self.store.loans(), [(2, 10)])
        self.assertEqual(self.store.reservations(10), [(3, "Leitor 3")])

    def test_reservation_limits(self):
        self.library.loan(1, 10)
        self.library.reserve(2, 10)
        with self.assertRaisesRegex(RuleViolation, Error.ALREADY_RESERVED):
            self.library.reserve(2, 10)
        self.library.reserve(3, 10)
        self.library.reserve(4, 10)
        with self.assertRaisesRegex(RuleViolation, Error.FULL):
            self.library.reserve(5, 10)

    def test_cancel_reservation_frees_queue_slot(self):
        self.library.loan(1, 10)
        self.library.reserve(2, 10)
        self.library.reserve(3, 10)
        self.library.reserve(4, 10)
        with self.assertRaisesRegex(RuleViolation, Error.FULL):
            self.library.reserve(5, 10)
        self.library.cancel_reservation(3, 10)
        self.assertEqual(self.observed[-1], Event("cancelamento_reserva", 3, 10))
        self.assertEqual(self.store.reservations(10), [(2, "Leitor 2"), (4, "Leitor 4")])
        self.library.reserve(5, 10)
        self.assertEqual(
            self.store.reservations(10),
            [(2, "Leitor 2"), (4, "Leitor 4"), (5, "Leitor 5")],
        )
        with self.assertRaisesRegex(RuleViolation, Error.NOT_RESERVED):
            self.library.cancel_reservation(3, 10)

    def test_active_loan_and_invalid_return(self):
        self.library.register_book(Book(20, "Outro", 1))
        self.library.loan(1, 10)
        with self.assertRaisesRegex(RuleViolation, Error.ACTIVE):
            self.library.loan(1, 20)
        with self.assertRaisesRegex(RuleViolation, Error.NOT_BORROWED):
            self.library.return_book(2, 10)
        self.assertEqual(self.store.loans(), [(1, 10)])

    def test_rolls_back_if_history_cannot_be_written(self):
        self.store.connection.execute("DROP TABLE history")
        count = len(self.observed)
        with self.assertRaises(StorageError):
            self.library.loan(1, 10)
        self.assertEqual(self.store.books(), [(10, "Livro", 1)])
        self.assertEqual(self.store.loans(), [])
        self.assertEqual(len(self.observed), count)

    def test_return_rolls_back_if_history_cannot_be_written(self):
        self.library.loan(1, 10)
        self.library.reserve(2, 10)
        self.store.connection.execute("DROP TABLE history")
        event_count = len(self.observed)
        with self.assertRaises(StorageError):
            self.library.return_book(1, 10)
        self.assertEqual(self.store.loans(), [(1, 10)])
        self.assertEqual(self.store.books(), [(10, "Livro", 0)])
        self.assertEqual(self.store.reservations(10), [(2, "Leitor 2")])
        self.assertEqual(len(self.observed), event_count)

    def test_observer_failure_does_not_skip_next_subscriber(self):
        def fail(_event):
            raise OSError("Saida indisponivel")

        with self.assertLogs("biblioteca.application", "ERROR"):
            Events(fail, self.observed.append).publish(Event("teste"))
        self.assertEqual(self.observed[-1], Event("teste"))


class PersistenceTest(unittest.TestCase):
    def test_reopen(self):
        with tempfile.TemporaryDirectory() as directory:
            database = Path(directory, "biblioteca.db")
            with closing(sqlite3.connect(database)) as connection:
                store = SQLiteStore(connection)
                library = Library(store.transaction, Events())
                library.register_client(1, "Leitor")
                library.register_book(Book(10, "Livro", 1))
                library.loan(1, 10)
            with closing(sqlite3.connect(database)) as connection:
                store = SQLiteStore(connection)
                self.assertEqual(store.loans(), [(1, 10)])
                self.assertEqual(store.history()[0][1:], ("emprestimo", 1, 10, None))

    def test_history_keeps_next_client_after_return(self):
        with closing(sqlite3.connect(":memory:")) as connection:
            store = SQLiteStore(connection)
            library = Library(store.transaction, Events())
            library.register_client(1, "Leitor 1")
            library.register_client(2, "Leitor 2")
            library.register_book(Book(10, "Livro", 1))
            library.loan(1, 10)
            library.reserve(2, 10)
            library.return_book(1, 10)
            self.assertEqual(store.history()[0][1:], ("devolucao", 1, 10, 2))

    def test_adds_next_client_column_to_old_database(self):
        with tempfile.TemporaryDirectory() as directory:
            database = Path(directory, "biblioteca.db")
            with closing(sqlite3.connect(database)) as connection, connection:
                connection.execute(
                    "CREATE TABLE history (id INTEGER PRIMARY KEY, timestamp TEXT NOT NULL "
                    "DEFAULT CURRENT_TIMESTAMP, operation TEXT NOT NULL, client INTEGER, "
                    "book INTEGER)"
                )
                connection.execute(
                    "INSERT INTO history(operation, client, book) VALUES ('emprestimo', 1, 10)"
                )
            with closing(sqlite3.connect(database)) as connection:
                store = SQLiteStore(connection)
                self.assertEqual(store.history()[0][1:], ("emprestimo", 1, 10, None))

    def test_cli_parsing_dispatch_and_log(self):
        with tempfile.TemporaryDirectory() as directory:
            database = Path(directory, "biblioteca.db")
            command = [sys.executable, "-m", "biblioteca", "--db", str(database), "--log"]
            invalid = subprocess.run(
                [*command, "cadastrar-cliente", "0", "Leitor"],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(invalid.returncode, 2)
            self.assertFalse(database.exists())
            creation = subprocess.run(
                [*command, "cadastrar-cliente", "1", "Leitor"],
                capture_output=True,
                text=True,
                check=True,
            )
            self.assertIn('"operation": "cadastro_cliente"', creation.stderr)
            listing = subprocess.run(
                [*command, "clientes"],
                capture_output=True,
                text=True,
                check=True,
            )
            self.assertEqual(listing.stdout.strip(), "1 | Leitor")

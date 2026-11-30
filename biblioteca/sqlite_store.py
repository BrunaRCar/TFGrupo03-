import sqlite3
from collections.abc import Iterator
from contextlib import contextmanager

from biblioteca.application import Event
from biblioteca.domain import Book, Circulation, Error, RuleViolation

SCHEMA = """
CREATE TABLE IF NOT EXISTS clients (code INTEGER PRIMARY KEY, name TEXT NOT NULL);
CREATE TABLE IF NOT EXISTS books (
    code INTEGER PRIMARY KEY, title TEXT NOT NULL, stock INTEGER NOT NULL CHECK (stock >= 0)
);
CREATE TABLE IF NOT EXISTS loans (
    client INTEGER PRIMARY KEY REFERENCES clients(code), book INTEGER NOT NULL REFERENCES books(code)
);
CREATE TABLE IF NOT EXISTS reservations (
    position INTEGER PRIMARY KEY, book INTEGER NOT NULL REFERENCES books(code),
    client INTEGER NOT NULL REFERENCES clients(code), UNIQUE (book, client)
);
CREATE TABLE IF NOT EXISTS history (
    id INTEGER PRIMARY KEY, timestamp TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP,
    operation TEXT NOT NULL, client INTEGER, book INTEGER, next_client INTEGER
);
"""
HISTORY_NEXT_CLIENT = "ALTER TABLE history ADD COLUMN next_client INTEGER"


class StorageError(Exception):
    pass


class SQLiteStore:
    def __init__(self, connection: sqlite3.Connection):
        self.connection = connection
        self.connection.execute("PRAGMA foreign_keys = ON")
        self.connection.executescript(SCHEMA)
        self._add_history_next_client()

    def _add_history_next_client(self) -> None:
        # Bancos criados antes do ADR 0006 nao tem a coluna; CREATE IF NOT EXISTS nao a inclui.
        columns = {row[1] for row in self.connection.execute("PRAGMA table_info(history)")}
        if "next_client" not in columns:
            with self.connection:
                self.connection.execute(HISTORY_NEXT_CLIENT)

    @contextmanager
    def transaction(self) -> Iterator["SQLiteStore"]:
        try:
            with self.connection:
                # Reserve a escrita antes de consultar estoque e fila nesta conexao.
                self.connection.execute("BEGIN IMMEDIATE")
                yield self
        except sqlite3.Error as error:
            raise StorageError("Falha ao gravar a operacao.") from error

    def _insert_registration(self, sql: str, values: tuple) -> None:
        if self.connection.execute(sql, values).rowcount == 0:
            raise RuleViolation(Error.DUPLICATE)

    def add_client(self, code: int, name: str) -> None:
        self._insert_registration(
            "INSERT INTO clients VALUES (?, ?) ON CONFLICT(code) DO NOTHING", (code, name)
        )

    def add_book(self, book: Book) -> None:
        self._insert_registration(
            "INSERT INTO books VALUES (?, ?, ?) ON CONFLICT(code) DO NOTHING",
            (book.code, book.title, book.stock),
        )

    def state(self, client: int, book: int) -> Circulation:
        found_client = self.connection.execute(
            "SELECT c.code, l.book FROM clients c LEFT JOIN loans l ON l.client=c.code "
            "WHERE c.code=?",
            (client,),
        ).fetchone()
        found_book = self.connection.execute(
            "SELECT code, title, stock FROM books WHERE code=?", (book,)
        ).fetchone()
        if found_client is None or found_book is None:
            raise RuleViolation(Error.UNKNOWN)
        queue = tuple(code for code, _ in self.reservations(book))
        return Circulation(Book(*found_book), found_client[1], queue)

    def loan(self, client: int, book: int) -> None:
        self.connection.execute("UPDATE books SET stock=stock-1 WHERE code=?", (book,))
        self.connection.execute("INSERT INTO loans VALUES (?, ?)", (client, book))
        self.connection.execute(
            "DELETE FROM reservations WHERE client=? AND book=?", (client, book)
        )

    def reserve(self, client: int, book: int) -> None:
        self.connection.execute(
            "INSERT INTO reservations(book, client) VALUES (?, ?)", (book, client)
        )

    def cancel_reservation(self, client: int, book: int) -> None:
        self.connection.execute(
            "DELETE FROM reservations WHERE client=? AND book=?", (client, book)
        )

    def return_book(self, client: int, book: int) -> None:
        self.connection.execute("DELETE FROM loans WHERE client=?", (client,))
        self.connection.execute("UPDATE books SET stock=stock+1 WHERE code=?", (book,))

    def record(self, event: Event) -> None:
        self.connection.execute(
            "INSERT INTO history(operation, client, book, next_client) VALUES (?, ?, ?, ?)",
            (event.operation, event.client, event.book, event.next_client),
        )

    def clients(self) -> list[tuple]:
        return self.connection.execute("SELECT code, name FROM clients ORDER BY code").fetchall()

    def books(self) -> list[tuple]:
        return self.connection.execute(
            "SELECT code, title, stock FROM books ORDER BY code"
        ).fetchall()

    def loans(self) -> list[tuple]:
        return self.connection.execute("SELECT client, book FROM loans ORDER BY client").fetchall()

    def reservations(self, book: int) -> list[tuple]:
        return self.connection.execute(
            "SELECT c.code, c.name FROM reservations r JOIN clients c ON c.code=r.client "
            "WHERE r.book=? ORDER BY r.position",
            (book,),
        ).fetchall()

    def history(self) -> list[tuple]:
        return self.connection.execute(
            "SELECT timestamp, operation, client, book, next_client FROM history ORDER BY id DESC"
        ).fetchall()

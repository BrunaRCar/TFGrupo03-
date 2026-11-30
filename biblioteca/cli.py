import argparse
import json
import logging
import sqlite3
import sys
from collections.abc import Callable
from contextlib import closing
from dataclasses import asdict, dataclass

from biblioteca.application import Event, Events, Library, Queries
from biblioteca.domain import Book, RuleViolation
from biblioteca.sqlite_store import SQLiteStore, StorageError

logger = logging.getLogger("biblioteca.eventos")


def log_event(event: Event) -> None:
    logger.info(json.dumps(asdict(event)))


def show_priority(event: Event) -> None:
    if event.next_client is not None:
        print(f"Proximo cliente da fila do livro {event.book}: {event.next_client}")


def positive_int(value: str) -> int:
    number = stock_int(value)
    if number == 0:
        raise argparse.ArgumentTypeError("use um codigo positivo")
    return number


def stock_int(value: str) -> int:
    try:
        number = int(value)
    except ValueError as error:
        raise argparse.ArgumentTypeError("use um numero inteiro") from error
    if not 0 <= number <= 2_147_483_647:
        raise argparse.ArgumentTypeError("use um inteiro entre 0 e 2147483647")
    return number


@dataclass(frozen=True)
class Argument:
    name: str
    parse: Callable[[str], int | str] = str


@dataclass(frozen=True)
class Command:
    name: str
    description: str
    action: Callable[..., list[tuple] | None]
    arguments: tuple[Argument, ...] = ()

    def register(self, subparsers) -> None:
        parser = subparsers.add_parser(self.name, help=self.description)
        for argument in self.arguments:
            parser.add_argument(argument.name, type=argument.parse)
        parser.set_defaults(command=self)

    def execute(self, options: argparse.Namespace, library: Library, queries: Queries) -> None:
        result = self.action(
            library, queries, *(getattr(options, argument.name) for argument in self.arguments)
        )
        if result is None:
            print("Operacao concluida.")
            return
        for row in result:
            print(" | ".join("-" if field is None else str(field) for field in row))
        if not result:
            print("Nenhum registro.")


def commands() -> tuple[Command, ...]:
    client = Argument("cliente", positive_int)
    book = Argument("livro", positive_int)

    def add_book(library: Library, _queries: Queries, code: int, title: str, stock: int) -> None:
        library.register_book(Book(code, title, stock))

    return (
        Command(
            "cadastrar-cliente",
            "Cadastra um leitor",
            lambda lib, _, *args: lib.register_client(*args),
            (client, Argument("nome")),
        ),
        Command(
            "cadastrar-livro",
            "Adiciona um titulo",
            add_book,
            (book, Argument("titulo"), Argument("estoque", stock_int)),
        ),
        Command(
            "emprestar",
            "Registra um emprestimo",
            lambda lib, _, *args: lib.loan(*args),
            (client, book),
        ),
        Command(
            "reservar",
            "Entra na fila de espera",
            lambda lib, _, *args: lib.reserve(*args),
            (client, book),
        ),
        Command(
            "cancelar-reserva",
            "Sai da fila de espera",
            lambda lib, _, *args: lib.cancel_reservation(*args),
            (client, book),
        ),
        Command(
            "devolver",
            "Devolve um exemplar",
            lambda lib, _, *args: lib.return_book(*args),
            (client, book),
        ),
        Command("clientes", "Lista os leitores", lambda _, query, *args: query.clients(*args)),
        Command("livros", "Lista o catalogo", lambda _, query, *args: query.books(*args)),
        Command(
            "emprestimos", "Lista emprestimos ativos", lambda _, query, *args: query.loans(*args)
        ),
        Command(
            "fila",
            "Lista a fila de um titulo",
            lambda _, query, *args: query.reservations(*args),
            (book,),
        ),
        Command(
            "historico",
            "Exibe o historico de operacoes",
            lambda _, query, *args: query.history(*args),
        ),
    )


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="biblioteca")
    parser.add_argument("--db", default="biblioteca.db", help="caminho do arquivo SQLite")
    parser.add_argument("--log", action="store_true", help="emite eventos JSON no stderr")
    # O caminho e os comandos sao validados antes de criar o banco.
    subparsers = parser.add_subparsers(required=True)
    for command in commands():
        command.register(subparsers)
    options = parser.parse_args(argv)
    if options.log:
        logging.basicConfig(level=logging.INFO, format="%(message)s")
    events = Events(show_priority, log_event) if options.log else Events(show_priority)
    try:
        with closing(sqlite3.connect(options.db)) as connection:
            store = SQLiteStore(connection)
            library = Library(store.transaction, events)
            options.command.execute(options, library, store)
    except RuleViolation as error:
        print(error, file=sys.stderr)
        return 2
    except (sqlite3.Error, StorageError) as error:
        print(f"Erro de armazenamento: {error}", file=sys.stderr)
        return 1
    return 0

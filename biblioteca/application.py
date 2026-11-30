import logging
from collections.abc import Callable
from contextlib import AbstractContextManager
from dataclasses import dataclass
from typing import Protocol

from biblioteca.domain import Book, Circulation, Error, RuleViolation

logger = logging.getLogger(__name__)


@dataclass(frozen=True)
class Event:
    operation: str
    client: int | None = None
    book: int | None = None
    next_client: int | None = None


Subscriber = Callable[[Event], None]


class Events:
    def __init__(self, *subscribers: Subscriber):
        self.subscribers = subscribers

    def publish(self, event: Event) -> None:
        for subscriber in self.subscribers:
            try:
                subscriber(event)
            except Exception:
                # A transacao ja terminou, e os demais assinantes ainda precisam receber o evento.
                logger.exception("Falha ao processar evento %s", event.operation)


class CirculationStore(Protocol):
    def add_client(self, code: int, name: str) -> None: ...
    def add_book(self, book: Book) -> None: ...
    def state(self, client: int, book: int) -> Circulation: ...
    def loan(self, client: int, book: int) -> None: ...
    def reserve(self, client: int, book: int) -> None: ...
    def cancel_reservation(self, client: int, book: int) -> None: ...
    def return_book(self, client: int, book: int) -> None: ...
    def record(self, event: Event) -> None: ...


class Queries(Protocol):
    def clients(self) -> list[tuple]: ...
    def books(self) -> list[tuple]: ...
    def loans(self) -> list[tuple]: ...
    def reservations(self, book: int) -> list[tuple]: ...
    def history(self) -> list[tuple]: ...


Transaction = Callable[[], AbstractContextManager[CirculationStore]]


class Library:
    def __init__(self, transaction: Transaction, events: Events):
        self.transaction = transaction
        self.events = events

    def register_client(self, code: int, name: str) -> None:
        if code <= 0 or not name.strip():
            raise RuleViolation(Error.INVALID)
        with self.transaction() as store:
            store.add_client(code, name.strip())
            event = Event("cadastro_cliente", client=code)
            store.record(event)
        self.events.publish(event)

    def register_book(self, book: Book) -> None:
        if book.code <= 0 or book.stock < 0 or not book.title.strip():
            raise RuleViolation(Error.INVALID)
        with self.transaction() as store:
            store.add_book(book)
            event = Event("cadastro_livro", book=book.code)
            store.record(event)
        self.events.publish(event)

    def loan(self, client: int, book: int) -> None:
        with self.transaction() as store:
            store.state(client, book).check_loan(client)
            store.loan(client, book)
            event = Event("emprestimo", client, book)
            store.record(event)
        self.events.publish(event)

    def reserve(self, client: int, book: int) -> None:
        with self.transaction() as store:
            store.state(client, book).check_reservation(client)
            store.reserve(client, book)
            event = Event("reserva", client, book)
            store.record(event)
        self.events.publish(event)

    def cancel_reservation(self, client: int, book: int) -> None:
        with self.transaction() as store:
            store.state(client, book).check_cancel(client)
            store.cancel_reservation(client, book)
            event = Event("cancelamento_reserva", client, book)
            store.record(event)
        self.events.publish(event)

    def return_book(self, client: int, book: int) -> None:
        with self.transaction() as store:
            state = store.state(client, book)
            state.check_return()
            store.return_book(client, book)
            first = state.queue[0] if state.queue else None
            event = Event("devolucao", client, book, first)
            store.record(event)
        self.events.publish(event)

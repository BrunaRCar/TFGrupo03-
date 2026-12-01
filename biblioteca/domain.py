from dataclasses import dataclass
from enum import StrEnum


class Error(StrEnum):
    INVALID = "Dados invalidos."
    DUPLICATE = "Codigo ja cadastrado."
    UNKNOWN = "Cliente ou livro inexistente."
    UNAVAILABLE = "Sem estoque. Use o comando reservar."
    AVAILABLE = "Livro disponivel para emprestimo."
    ACTIVE = "Cliente ja possui um emprestimo ativo."
    PRIORITY = "Emprestimo reservado para o primeiro da fila."
    ALREADY_RESERVED = "Cliente ja esta na fila."
    NOT_RESERVED = "Cliente nao esta na fila."
    FULL = "Fila cheia."
    NOT_BORROWED = "Este livro nao esta emprestado para o cliente."


class RuleViolation(Exception):
    pass


@dataclass(frozen=True)
class Book:
    code: int
    title: str
    stock: int


@dataclass(frozen=True)
class Circulation:
    book: Book
    active_book: int | None
    queue: tuple[int, ...]

    def check_loan(self, client: int) -> None:
        if self.active_book == self.book.code:
            raise RuleViolation(Error.ACTIVE)
        if not self.book.stock:
            raise RuleViolation(Error.UNAVAILABLE)
        if self.active_book is not None:
            raise RuleViolation(Error.ACTIVE)
        if self.queue and self.queue[0] != client:
            raise RuleViolation(Error.PRIORITY)

    def check_reservation(self, client: int) -> None:
        if self.active_book == self.book.code:
            raise RuleViolation(Error.ACTIVE)
        if self.book.stock:
            raise RuleViolation(Error.AVAILABLE)
        if client in self.queue:
            raise RuleViolation(Error.ALREADY_RESERVED)
        if len(self.queue) >= 3:
            raise RuleViolation(Error.FULL)

    def check_return(self) -> None:
        if self.active_book != self.book.code:
            raise RuleViolation(Error.NOT_BORROWED)

    def check_cancel(self, client: int) -> None:
        if client not in self.queue:
            raise RuleViolation(Error.NOT_RESERVED)

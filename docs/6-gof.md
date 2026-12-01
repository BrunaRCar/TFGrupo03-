# Padrões GoF

## Command — comportamental

O terminal precisa despachar cadastro, circulação e consulta de formas diferentes. Cada `Command` transporta uma solicitação como objeto com nome, argumentos e ação. O parser seleciona o objeto e a composição usa o mesmo método para despachar qualquer comando. A inclusão de um comando fica concentrada na tabela: `cancelar-reserva` entrou só como mais um `Command`, sem alterar `register` nem `execute`. O custo é encapsular e vincular ações que poderiam ser chamadas diretamente.

```python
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

```

[biblioteca/cli.py, linhas 50–73](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/cli.py#L50-L73)

```python
        Command(
            "cancelar-reserva",
            "Sai da fila de espera",
            lambda lib, _, *args: lib.cancel_reservation(*args),
            (client, book),
        ),
```

[biblioteca/cli.py, linhas 107–112](https://github.com/BrunaRCar/TFGrupo03-/blob/f7cc83054aba15f854f15d23c50ffa8fc2feafd0/biblioteca/cli.py#L107-L112)

```mermaid
classDiagram
    class Command {
      +register(subparsers)
      +execute(options, library, queries)
    }
    class Argument
    class Library
    class Queries {
      <<interface>>
    }
    Command o-- Argument
    Command ..> Library : ações de circulação
    Command ..> Queries : ações de consulta
```

## Adapter — estrutural

A aplicação pede o estado da circulação e o registro do empréstimo. A conexão SQLite oferece execução de SQL e tuplas como respostas. `SQLiteStore` adapta essas operações ao contrato da aplicação e monta o objeto de domínio. O custo é manter o mapeamento de parâmetros, linhas e exceções.

```python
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
```

[biblioteca/sqlite_store.py, linhas 62–74](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/sqlite_store.py#L62-L74)

```mermaid
classDiagram
    class Library
    class CirculationStore {
      <<interface>>
      +state(client, book)
      +loan(client, book)
      +record(event)
    }
    class SQLiteStore
    class Connection
    Library ..> CirculationStore
    SQLiteStore ..|> CirculationStore
    SQLiteStore --> Connection : traduz operações em SQL
```

## Observer — comportamental

Depois de confirmar uma devolução, o sistema pode avisar a pessoa operadora sobre a prioridade e registrar um evento de diagnóstico. `Events` distribui o evento aos assinantes registrados pelo terminal. Os efeitos podem evoluir de forma independente. O custo é seguir um despacho indireto e lidar com falhas dos assinantes após o commit.

```python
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
```

[biblioteca/application.py, linhas 23–33](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/application.py#L23-L33)

```mermaid
classDiagram
    class Library
    class Events {
      +publish(event)
    }
    class Subscriber {
      <<callable>>
    }
    class LogEvent {
      <<função>>
    }
    class ShowPriority {
      <<função>>
    }
    Library --> Events
    Events o-- Subscriber
    LogEvent ..|> Subscriber
    ShowPriority ..|> Subscriber
```

Referência dos nomes e categorias: [Refactoring Guru](https://refactoring.guru/pt-br/design-patterns).

# SOLID

## S — Responsabilidade única

`Circulation.check_return` verifica se o cliente pode devolver aquele livro. O caso de uso cuida da transação, e o terminal apresenta o resultado. A regra pode mudar sem alterar a leitura de argumentos ou a gravação do estoque.

```python
    def check_return(self) -> None:
        if self.active_book != self.book.code:
            raise RuleViolation(Error.NOT_BORROWED)
```

[biblioteca/domain.py, linhas 55–57](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/domain.py#L55-L57)

## O — Aberto para extensão, fechado para modificação

O ponto de composição adiciona `log_event` à lista de assinantes quando solicitado. O mecanismo que publica e os casos de uso não precisam conhecer cada novo destino. O mesmo vale para a tabela de `Command`: `cancelar-reserva` entrou como mais uma entrada, sem mudar o despacho em `execute`.

```python
    options = parser.parse_args(argv)
    if options.log:
        logging.basicConfig(level=logging.INFO, format="%(message)s")
    events = Events(show_priority, log_event) if options.log else Events(show_priority)
    try:
        with closing(sqlite3.connect(options.db)) as connection:
            store = SQLiteStore(connection)
            library = Library(store.transaction, events)
            options.command.execute(options, library, store)
```

[biblioteca/cli.py, linhas 140–148](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/cli.py#L140-L148)

## L — Substituição de Liskov

O publicador aceita funções com contrato `Subscriber`: recebem o mesmo `Event`, devolvem `None` e não controlam a transação. No mesmo ponto de inscrição, `show_priority` pode ser trocado por `log_event` ou por `list.append` para capturar eventos em teste. Cada implementação preserva o contrato de receber o evento, mesmo quando não há próximo cliente.

```python
def log_event(event: Event) -> None:
    logger.info(json.dumps(asdict(event)))


def show_priority(event: Event) -> None:
    if event.next_client is not None:
        print(f"Proximo cliente da fila do livro {event.book}: {event.next_client}")
```

[biblioteca/cli.py, linhas 17–23](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/cli.py#L17-L23)

```python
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
```

[biblioteca/application.py, linhas 20–33](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/application.py#L20-L33)

## I — Segregação de interfaces

O lado de leitura do terminal recebe um `Queries`. A interface permite listar catálogo, empréstimos e reservas sem expor métodos de mutação aos comandos de consulta.

```python
class Queries(Protocol):
    def clients(self) -> list[tuple]: ...
    def books(self) -> list[tuple]: ...
    def loans(self) -> list[tuple]: ...
    def reservations(self, book: int) -> list[tuple]: ...
    def history(self) -> list[tuple]: ...
```

[biblioteca/application.py, linhas 46–51](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/application.py#L46-L51)

## D — Inversão de dependência

A aplicação declara o contrato `Transaction` e o recebe pelo construtor. A conexão com SQLite permanece na composição. Isso permite testar os casos de uso sem abrir o programa interativo.

```python
Transaction = Callable[[], AbstractContextManager[CirculationStore]]


class Library:
    def __init__(self, transaction: Transaction, events: Events):
        self.transaction = transaction
        self.events = events
```

[biblioteca/application.py, linhas 54–60](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/application.py#L54-L60)

```python
    try:
        with closing(sqlite3.connect(options.db)) as connection:
            store = SQLiteStore(connection)
            library = Library(store.transaction, events)
            options.command.execute(options, library, store)
```

[biblioteca/cli.py, linhas 144–148](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/cli.py#L144-L148)

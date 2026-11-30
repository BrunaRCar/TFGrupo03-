# Arquitetura

## Plano macro

O sistema é um monolito modular. Um processo atende o operador e aciona todos os casos de uso. É adequado quando uma biblioteca opera localmente e catálogo, reserva e empréstimo precisam evoluir juntos. O estilo perderia atratividade se equipes e unidades precisassem implantar ou escalar partes do sistema separadamente. O custo real é coordenar mudanças e releases dos módulos no mesmo projeto. A composição fica concentrada no terminal.

```python
    try:
        with closing(sqlite3.connect(options.db)) as connection:
            store = SQLiteStore(connection)
            library = Library(store.transaction, events)
            options.command.execute(options, library, store)
```

[biblioteca/cli.py, linhas 144–148](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/cli.py#L144-L148)

Microsserviços foram considerados e descartados porque dividir empréstimo, estoque e filas criaria coordenação remota para uma operação hoje transacional. Uma aplicação web cliente-servidor também foi considerada. Ela exigiria servidor, interface remota e autenticação, embora a operação prevista seja local. Veja [ADR 0001](../adrs/0001-monolito-modular.md) e [ADR 0004](../adrs/0004-execucao-local.md).

## Plano interno

O terminal em `biblioteca/cli.py` recebe comandos, `biblioteca/application.py` orquestra operações e declara portas, `biblioteca/domain.py` concentra as regras e `biblioteca/sqlite_store.py` traduz leituras e escritas em SQL. O diagrama de componentes representa essa organização. O caso de uso chama a regra de domínio antes da gravação, por meio da porta de persistência.

```python
    def loan(self, client: int, book: int) -> None:
        with self.transaction() as store:
            store.state(client, book).check_loan(client)
            store.loan(client, book)
            event = Event("emprestimo", client, book)
            store.record(event)
        self.events.publish(event)
```

[biblioteca/application.py, linhas 80–86](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/application.py#L80-L86)

## C4 — contexto

```mermaid
flowchart LR
    O["Pessoa operadora da biblioteca"] -->|chamada: opera a circulação| S["Sistema Biblioteca"]
    S -->|fluxo: resultados e prioridade| O
```

## C4 — contêineres

```mermaid
flowchart LR
    O["Pessoa operadora"]
    subgraph B["Sistema Biblioteca"]
        A["Aplicação CLI · Python"]
        D[("Banco local · SQLite")]
    end
    O -->|chamada: comando| A
    A -->|arquivo: dados SQLite| D
    A -->|fluxo: saída de terminal| O
```

## C4 — componentes

```mermaid
flowchart LR
    subgraph B["Aplicação CLI · Python"]
        C["Terminal · cli.py"]
        A["Casos de uso e portas · application.py"]
        R["Regras de circulação · domain.py"]
        S["Adaptador · sqlite_store.py"]
        O["Assinantes · cli.py"]
    end
    D[("Arquivo SQLite")]
    C -->|chamada| A
    C -->|chamada: consultas| S
    A -->|chamada| R
    A -->|chamada via porta de persistência| S
    A -->|evento síncrono| O
    S -->|arquivo| D
```

## Sequência — devolução de livro

A devolução recupera a posição da fila antes de gravar. O evento só é publicado após o encerramento bem-sucedido da transação.

```python
    def return_book(self, client: int, book: int) -> None:
        with self.transaction() as store:
            state = store.state(client, book)
            state.check_return()
            store.return_book(client, book)
            first = state.queue[0] if state.queue else None
            event = Event("devolucao", client, book, first)
            store.record(event)
        self.events.publish(event)
```

[biblioteca/application.py, linhas 96–104](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/application.py#L96-L104)

```mermaid
sequenceDiagram
    actor O as Operador
    participant C as Command
    participant L as Library
    participant S as SQLiteStore
    participant B as SQLite
    participant E as Events
    O->>C: chamada · devolver cliente livro
    C->>L: chamada · return_book
    L->>S: chamada · transaction e state
    S->>B: chamada · BEGIN IMMEDIATE e SELECT
    L->>L: chamada · check_return
    alt devolução válida
        L->>S: chamada · return_book e record
        S->>B: chamada · DELETE, UPDATE, INSERT e COMMIT
        L->>E: evento · devolução confirmada
        E-->>O: fluxo · próximo cliente, se houver
    else regra recusada ou falha ao gravar
        S->>B: chamada · ROLLBACK
        C-->>O: fluxo · erro no terminal
    end
```

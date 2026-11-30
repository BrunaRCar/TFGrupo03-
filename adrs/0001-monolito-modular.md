# ADR 0001 — Monolito modular

**Status:** Proposto para revisão do grupo.

## Contexto

As operações compartilham acervo, empréstimos e reservas.

## Decisão

Executar terminal, aplicação, domínio e persistência no mesmo processo.

## Alternativas consideradas

Microsserviços exigiriam coordenar remotamente os dados. Um único arquivo manteria as responsabilidades juntas.

## Consequências

Implantação conjunta e chamadas locais. Releases e escala continuam compartilhados.

## Implementação

[PR #1 — Implementação da circulação](https://github.com/BrunaRCar/TFGrupo03-/pull/1)

```python
    try:
        with closing(sqlite3.connect(options.db)) as connection:
            store = SQLiteStore(connection)
            library = Library(store.transaction, events)
            options.command.execute(options, library, store)
```

[biblioteca/cli.py, linhas 144–148](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/cli.py#L144-L148)

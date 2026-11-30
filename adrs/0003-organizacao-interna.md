# ADR 0003 — Casos de uso com portas

**Status:** Proposto para revisão do grupo.

## Contexto

A versão C mistura mensagens do terminal, regras e mutações.

## Decisão

Extrair casos de uso e regras, com interfaces de escrita e consulta e injeção da função de transação.

## Alternativas consideradas

Acesso direto ao SQLite no caso de uso acoplaria regras ao SQL. Um framework de injeção adicionaria uma dependência para uma composição pequena.

## Consequências

As regras podem ser verificadas fora do terminal. As portas acrescentam contratos que precisam evoluir com o código.

## Implementação

[PR #1 — Implementação da circulação](https://github.com/BrunaRCar/TFGrupo03-/pull/1)

```python
Transaction = Callable[[], AbstractContextManager[CirculationStore]]


class Library:
    def __init__(self, transaction: Transaction, events: Events):
        self.transaction = transaction
        self.events = events
```

[biblioteca/application.py, linhas 54–60](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/application.py#L54-L60)

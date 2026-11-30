# ADR 0005 — Histórico transacional e eventos após confirmação

**Status:** Substituído pelo [ADR 0006](0006-historico-com-proximo-da-fila.md).

## Contexto

A operação precisa de um histórico consultável, de aviso de prioridade e de sinais para diagnosticar falhas.

## Decisão

Gravar o histórico na transação e publicar evento síncrono após a confirmação. Com --log, emitir o evento em JSON no stderr.

## Alternativas consideradas

Registrar tudo somente em stdout perderia histórico entre sessões. Publicar antes do commit poderia anunciar uma devolução desfeita.

## Consequências

O histórico acompanha a confirmação. Uma falha de assinante após o commit não desfaz a operação e a notificação não tem reenvio garantido.

## Implementação

[PR #1 — Implementação da circulação](https://github.com/BrunaRCar/TFGrupo03-/pull/1)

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

# ADR 0002 — Persistência em SQLite

**Status:** Proposto para revisão do grupo.

## Contexto

A biblioteca precisa recuperar seus dados entre sessões e gravar histórico e circulação juntos.

## Decisão

Usar um arquivo SQLite e iniciar a transação antes das verificações de circulação.

## Alternativas consideradas

O armazenamento em memória perde os dados no encerramento. Uma solução com arquivo JSON exigiria implementar bloqueio e recuperação. PostgreSQL acrescentaria um serviço.

## Consequências

Gravação atômica e persistência local. Escritas concorrentes aguardam o bloqueio.

## Implementação

[PR #1 — Implementação da circulação](https://github.com/BrunaRCar/TFGrupo03-/pull/1)

```python
    @contextmanager
    def transaction(self) -> Iterator["SQLiteStore"]:
        try:
            with self.connection:
                # Reserve a escrita antes de consultar estoque e fila nesta conexao.
                self.connection.execute("BEGIN IMMEDIATE")
                yield self
        except sqlite3.Error as error:
            raise StorageError("Falha ao gravar a operacao.") from error
```

[biblioteca/sqlite_store.py, linhas 37–45](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/sqlite_store.py#L37-L45)

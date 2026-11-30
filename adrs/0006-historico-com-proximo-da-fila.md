# ADR 0006 — Histórico registra o próximo cliente da fila

**Status:** Proposto para revisão do grupo. Substitui o [ADR 0005](0005-auditoria.md).

## Contexto

O ADR 0005 grava no histórico a operação, o cliente e o livro, e publica o evento após o commit. O aviso de prioridade da devolução ("Proximo cliente da fila do livro X: Y") só existe no evento: aparece no terminal e, com `--log`, no stderr. O próprio ADR 0005 registra a consequência: a notificação não tem reenvio garantido. Se o terminal for fechado, se o assinante falhar ou se a pessoa operadora não ler a mensagem, o sistema perde quem tinha prioridade naquela devolução. Para descobrir, seria preciso consultar a fila atual, que já pode ter mudado.

## Decisão

Manter o histórico transacional e a publicação após o commit do ADR 0005. Além disso, gravar no histórico o `next_client` do evento, na mesma transação da devolução, e exibi-lo no comando `historico`. Bancos criados antes desta decisão recebem a coluna ao abrir a aplicação (`ALTER TABLE ... ADD COLUMN`). Os registros antigos ficam com o valor vazio.

## Alternativas consideradas

- **Manter o ADR 0005 como está.** Descartada: o aviso de prioridade continuaria dependendo de alguém ler o terminal na hora.
- **Tabela de notificações pendentes, com reenvio (outbox).** Resolve o reenvio, mas exige um processo que leia e marque as entregas. A aplicação é uma CLI local sem processo contínuo (ADR 0004), então o custo não se paga agora.
- **Recalcular a prioridade pela tabela `reservations`.** Descartada: a fila muda depois de cada empréstimo e não guarda quem era o primeiro em cada devolução passada.

## Consequências

**Positivas:** a prioridade de cada devolução sobrevive ao encerramento do programa e a falhas do assinante, porque é gravada e revertida junto com a operação. A pessoa operadora consulta o histórico em vez de depender da saída do terminal.

**Negativas:** a tabela `history` ganha uma coluna que só tem valor em devoluções com fila. A abertura do banco passa a verificar o esquema e, uma vez, alterar a tabela. O histórico guarda o registro, mas ninguém é avisado de novo. O reenvio ativo continua fora do escopo.

## Implementação

[PR #3 — Histórico com o próximo da fila](https://github.com/BrunaRCar/TFGrupo03-/pull/3)

```python
    def _add_history_next_client(self) -> None:
        # Bancos criados antes do ADR 0006 nao tem a coluna; CREATE IF NOT EXISTS nao a inclui.
        columns = {row[1] for row in self.connection.execute("PRAGMA table_info(history)")}
        if "next_client" not in columns:
            with self.connection:
                self.connection.execute(HISTORY_NEXT_CLIENT)
```

[biblioteca/sqlite_store.py, linhas 39–44](https://github.com/BrunaRCar/TFGrupo03-/blob/2aeb3649d76511e39fcf0fa57a70b48c48246768/biblioteca/sqlite_store.py#L39-L44)

```python
    def record(self, event: Event) -> None:
        self.connection.execute(
            "INSERT INTO history(operation, client, book, next_client) VALUES (?, ?, ?, ?)",
            (event.operation, event.client, event.book, event.next_client),
        )
```

[biblioteca/sqlite_store.py, linhas 101–105](https://github.com/BrunaRCar/TFGrupo03-/blob/2aeb3649d76511e39fcf0fa57a70b48c48246768/biblioteca/sqlite_store.py#L101-L105)

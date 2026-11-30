# Conclusão e referências

A refatoração preservou a prioridade na fila e tornou possível conferir que o histórico e o empréstimo sobrevivem ao encerramento do programa. A gravação pode falhar mesmo com os dados já validados. O teste de rollback exercita esse cenário e verifica que o sistema não publica o evento de uma operação revertida.

```python
    def test_rolls_back_if_history_cannot_be_written(self):
        self.store.connection.execute("DROP TABLE history")
        count = len(self.observed)
        with self.assertRaises(StorageError):
            self.library.loan(1, 10)
        self.assertEqual(self.store.books(), [(10, "Livro", 1)])
        self.assertEqual(self.store.loans(), [])
        self.assertEqual(len(self.observed), count)
```

[tests/test_library.py, linhas 57–64](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/tests/test_library.py#L57-L64)

A publicação após o commit funciona para avisos locais. Uma falha de notificação fica no log e pode exigir intervenção da pessoa operadora. Se o projeto passasse a enviar notificações externas, a equipe avaliaria persistir as notificações a entregar e reprocessá-las fora da operação de circulação.

```python
    def publish(self, event: Event) -> None:
        for subscriber in self.subscribers:
            try:
                subscriber(event)
            except Exception:
                # A transacao ja terminou, e os demais assinantes ainda precisam receber o evento.
                logger.exception("Falha ao processar evento %s", event.operation)
```

[biblioteca/application.py, linhas 27–33](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/application.py#L27-L33)

## Referências

- [biblioteca_v8_brunaCardoso.c](../biblioteca_v8_brunaCardoso.c), fonte original fornecido por Bruna. Data e licença não informadas.
- Livro da disciplina. Autor, edição, ano e link a confirmar com o material da turma.
- Alexander Shvets. [Padrões de Projeto](https://refactoring.guru/pt-br/design-patterns) e [Refactoring](https://refactoring.guru/pt-br/refactoring). Consultados em 2026.
- ISO/IEC. [ISO/IEC 25010:2023 — Product quality model](https://www.iso.org/standard/78176.html). 2023.
- Astral. [Ruff — documentação](https://docs.astral.sh/ruff/). Consultada em 2026.
- GitHub. [Obter links permanentes em arquivos](https://docs.github.com/pt/repositories/working-with-files/using-files/getting-permanent-links-to-files). Consultada em 2026.

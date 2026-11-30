# Contexto

A pessoa que opera uma biblioteca pequena precisa descobrir quais exemplares estão disponíveis, preservar a ordem de atendimento das reservas e recuperar o histórico entre sessões. O sistema inclui cadastro, consulta, empréstimo, devolução, reserva e cancelamento de reserva. Quarentena de exemplares, multas, prazos, autenticação e atendimento remoto ficam fora do escopo.

O fonte original já reduzia o estoque, vinculava o livro ao cliente e retirava a primeira reserva após o empréstimo:

```c
    livro->estoque--; // Retira um exemplar do estoque disponível.
    cliente->livroEmprestado = livro->codigo; // Associa esse exemplar ao cliente original.
    if (primeiro != 0) { // Verifica se o empréstimo está atendendo uma reserva.
        retirarDaFila(&livro->espera); // Remove a primeira reserva somente após efetivar seu empréstimo.
    } // Encerra o atendimento da reserva.
```

[biblioteca_v8_brunaCardoso.c, linhas 376–380](https://github.com/BrunaRCar/TFGrupo03-/blob/67711c5b217f110dab3f23dd32e69a5aebac6f0f/biblioteca_v8_brunaCardoso.c#L376-L380)

A versão da disciplina preserva essas regras em um caso de uso transacional que registra o histórico antes de anunciar a operação concluída:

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

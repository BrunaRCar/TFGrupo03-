# Atributos de qualidade

## Adequação funcional

A prioridade da fila é mais importante para a operação que ampliar a quantidade de relatórios. A separação das regras de empréstimo documentada no [ADR 0003](../adrs/0003-organizacao-interna.md) permite verificar o resultado diretamente. O critério é recusar a tentativa do segundo da fila enquanto o primeiro tiver prioridade.

```python
        if self.active_book is not None:
            raise RuleViolation(Error.ACTIVE)
        if self.queue and self.queue[0] != client:
            raise RuleViolation(Error.PRIORITY)
```

[biblioteca/domain.py, linhas 40–43](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/domain.py#L40-L43)

## Confiabilidade

Perder empréstimos entre sessões ou confirmar uma operação parcialmente gravada é mais grave neste escopo que aumentar a taxa de escrita. O [ADR 0002](../adrs/0002-sqlite.md) reúne estoque, empréstimo, fila e histórico em uma transação. Os critérios são recuperar um empréstimo após reabrir o arquivo e conservar o estoque e os empréstimos quando falhar a gravação de histórico.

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

## Manutenibilidade

Alterar ou verificar uma regra de circulação sem mexer no terminal é mais importante que oferecer acesso remoto. Pelo [ADR 0003](../adrs/0003-organizacao-interna.md), os casos de uso aceitam uma função de transação e o publicador de eventos. O critério de verificação é executar o caso de uso em teste sem ler entrada ou iniciar o terminal.

```python
    def setUp(self):
        connection = sqlite3.connect(":memory:")
        self.addCleanup(connection.close)
        self.store = SQLiteStore(connection)
        self.observed = []
        self.library = Library(self.store.transaction, Events(self.observed.append))
        for code in range(1, 6):
            self.library.register_client(code, f"Leitor {code}")
        self.library.register_book(Book(10, "Livro", 1))
```

[tests/test_library.py, linhas 15–23](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/tests/test_library.py#L15-L23)

## Trade-off

O SQLite serializa as escritas neste arquivo. Reservar a transação de escrita antes de ler a fila diminui as chances de duas operações decidirem a partir do mesmo estoque, com custo de espera entre escritores. A proteção aparece no [ADR 0002](../adrs/0002-sqlite.md).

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

# Clean Code

**Nomes e funções pequenas.** `check_reservation` recebe o cliente e expressa cada motivo de recusa em um ramo curto. A política fica reunida no domínio. Na versão original, `oferecerReserva` também perguntava pelo terminal e alterava a fila. A extração reduziu a responsabilidade da função e separou esse trecho do fluxo longo de empréstimo.

```python
    def check_reservation(self, client: int) -> None:
        if self.active_book == self.book.code:
            raise RuleViolation(Error.ACTIVE)
        if self.book.stock:
            raise RuleViolation(Error.AVAILABLE)
        if client in self.queue:
            raise RuleViolation(Error.ALREADY_RESERVED)
        if len(self.queue) >= 3:
            raise RuleViolation(Error.FULL)
```

[biblioteca/domain.py, linhas 45–53](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/domain.py#L45-L53)

**Duplicação, acoplamento e coesão.** As duas operações de cadastro reutilizam o tratamento de conflito de chave em `_insert_registration`. O adaptador reúne SQL e traduz conflitos em um erro do domínio.

```python
    def _insert_registration(self, sql: str, values: tuple) -> None:
        if self.connection.execute(sql, values).rowcount == 0:
            raise RuleViolation(Error.DUPLICATE)

    def add_client(self, code: int, name: str) -> None:
        self._insert_registration(
            "INSERT INTO clients VALUES (?, ?) ON CONFLICT(code) DO NOTHING", (code, name)
        )

    def add_book(self, book: Book) -> None:
        self._insert_registration(
            "INSERT INTO books VALUES (?, ?, ?) ON CONFLICT(code) DO NOTHING",
            (book.code, book.title, book.stock),
        )
```

[biblioteca/sqlite_store.py, linhas 47–60](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/sqlite_store.py#L47-L60)

**Comentário e erro explícito.** O comentário explica a razão de iniciar a transação antes das leituras. O adaptador preserva a causa original quando há falha de armazenamento.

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

**Verificação.** O Ruff usa regras de sintaxe e estilo (E4, E7, E9), Pyflakes (F), imports (I), erros comuns (B), modernização (UP) e simplificação (SIM). A verificação local passou. O workflow executa a mesma sequência nos PRs e no main.

```toml
[tool.ruff.lint]
select = ["E4", "E7", "E9", "F", "I", "B", "UP", "SIM"]

[tool.ruff.format]
quote-style = "double"
```

[pyproject.toml, linhas 6–10](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/pyproject.toml#L6-L10)

```yaml
      - run: python -m pip install -r requirements-dev.txt
      - run: python -m ruff check .
      - run: python -m ruff format --check .
      - run: python -m unittest discover -s tests -v
```

[.github/workflows/quality.yml, linhas 16–19](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/.github/workflows/quality.yml#L16-L19)

```shell
python -m pip install -r requirements-dev.txt
python -m ruff check .
python -m ruff format --check .
python -m unittest discover -s tests -v
```

Os testes cobrem fila FIFO, estoque, limite de reservas, empréstimo ativo, devolução indevida, rollback, falha de um assinante, persistência e despacho da CLI.

```python
    def test_fifo_and_stock(self):
        self.library.loan(1, 10)
        self.library.reserve(2, 10)
        self.library.reserve(3, 10)
        self.library.return_book(1, 10)
        self.assertEqual(self.observed[-1], Event("devolucao", 1, 10, 2))
        with self.assertRaisesRegex(RuleViolation, Error.PRIORITY):
            self.library.loan(3, 10)
        self.library.loan(2, 10)
        self.assertEqual(self.store.books(), [(10, "Livro", 0)])
        self.assertEqual(self.store.loans(), [(2, 10)])
        self.assertEqual(self.store.reservations(10), [(3, "Leitor 3")])
```

[tests/test_library.py, linhas 25–36](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/tests/test_library.py#L25-L36)

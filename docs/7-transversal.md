# Observabilidade

Com `--log`, o sistema escreve eventos JSON no stderr. Isso permite identificar qual operação foi confirmada e quais códigos participaram, sem misturar logs com a saída de consultas. O evento contém operação, cliente, livro e próximo cliente quando aplicável. O histórico persistente continua disponível pelo comando `historico` e, desde o [ADR 0006](../adrs/0006-historico-com-proximo-da-fila.md), também guarda o próximo cliente da fila em cada devolução.

```python
def log_event(event: Event) -> None:
    logger.info(json.dumps(asdict(event)))

```

[biblioteca/cli.py, linhas 17–19](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/cli.py#L17-L19)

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

```shell
python -m biblioteca --log devolver 1 10
```

O teste de CLI confirma que a saída estruturada aparece no stderr.

```python
                [*command, "cadastrar-cliente", "1", "Leitor"],
                capture_output=True,
                text=True,
                check=True,
            )
            self.assertIn('"operation": "cadastro_cliente"', creation.stderr)
            listing = subprocess.run(
                [*command, "clientes"],
                capture_output=True,
```

[tests/test_library.py, linhas 103–111](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/tests/test_library.py#L103-L111)

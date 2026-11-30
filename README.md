# Biblioteca — circulação de acervo

Aplicação de terminal para registrar leitores e livros, controlar empréstimos e devoluções e atender reservas na ordem de chegada. Base do trabalho: [biblioteca_v8_brunaCardoso.c](biblioteca_v8_brunaCardoso.c).

## Integrantes

- Bruna Rodrigues Cardoso
- Isaac Vitor Silva Bertonha
- Mariana Assis Ferreira
- Hector Lopes

## Executar

Use Python 3.12 ou superior. A aplicação usa a biblioteca padrão.

```shell
python -m biblioteca --help
python -m biblioteca cadastrar-cliente 1 "Ana"
python -m biblioteca cadastrar-cliente 2 "Beto"
python -m biblioteca cadastrar-cliente 3 "Carla"
python -m biblioteca cadastrar-livro 10 "Introdução a algoritmos" 1
python -m biblioteca emprestar 1 10
python -m biblioteca reservar 2 10
python -m biblioteca reservar 3 10
python -m biblioteca cancelar-reserva 3 10
python -m biblioteca --log devolver 1 10
python -m biblioteca emprestar 2 10
python -m biblioteca historico
```

Use `--db caminho.db` antes do comando para escolher outro arquivo SQLite. O padrão é `biblioteca.db`. As consultas disponíveis são `clientes`, `livros`, `emprestimos`, `fila CODIGO` e `historico`.

## Verificar

```shell
python -m pip install -r requirements-dev.txt
python -m ruff check .
python -m ruff format --check .
python -m unittest discover -s tests -v
```

## Documentação

1. [Contexto](docs/1-contexto.md)
2. [Qualidade](docs/2-qualidade.md)
3. [Arquitetura](docs/3-arquitetura.md)
4. [SOLID](docs/4-solid.md)
5. [Clean Code](docs/5-clean-code.md)
6. [GoF](docs/6-gof.md)
7. [Tema transversal](docs/7-transversal.md)
8. [Conclusão e referências](docs/8-conclusao.md)

[ADRs](adrs/) · [Fontes Mermaid](diagrams/) · [Verificação no GitHub Actions](.github/workflows/quality.yml)

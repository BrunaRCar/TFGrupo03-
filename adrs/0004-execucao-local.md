# ADR 0004 — Implantação como CLI local

**Status:** Proposto para revisão do grupo.

## Contexto

A operação proposta ocorre em uma estação de biblioteca.

## Decisão

Executar o módulo Python em uma instalação Python 3.12, com caminho de banco configurável.

## Alternativas consideradas

Uma interface web exigiria servidor e autenticação. Um contêiner exigiria runtime e volume adicional para executar os mesmos comandos.

## Consequências

Instalação simples e baixa dependência operacional. A estação local precisa manter o arquivo de dados e seus backups.

## Implementação

[PR #1 — Implementação da circulação](https://github.com/BrunaRCar/TFGrupo03-/pull/1)

```python
def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="biblioteca")
    parser.add_argument("--db", default="biblioteca.db", help="caminho do arquivo SQLite")
    parser.add_argument("--log", action="store_true", help="emite eventos JSON no stderr")
    # O caminho e os comandos sao validados antes de criar o banco.
```

[biblioteca/cli.py, linhas 132–136](https://github.com/BrunaRCar/TFGrupo03-/blob/16a11f639a903abbec0899d566a680d2a82663c3/biblioteca/cli.py#L132-L136)

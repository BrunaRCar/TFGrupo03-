#include <stdio.h> // Oferece funções para ler e escrever no terminal.
#include <stdlib.h> // Oferece strtol para conversão e malloc e free para gerenciar os nós.
#include <string.h> // Oferece funções para localizar e medir caracteres.
#include <ctype.h> // Permite reconhecer espaços na entrada.
#include <limits.h> // Fornece INT_MAX, o maior valor que cabe em int.
#include <errno.h> // Permite detectar números fora do intervalo de strtol.

#define TAM_TEXTO 121 // Reserva espaço para até 120 bytes de texto e o final da string.
#define SEM_EMPRESTIMO (-1) // Distingue um cliente livre dos códigos positivos de livros.
#define MAX_FILA 3 // Define quantos clientes podem esperar pelo mesmo livro.

typedef struct { // Agrupa os dados de controle de uma fila circular.
    int codigos[MAX_FILA]; // Guarda os códigos dos clientes que aguardam.
    int inicio; // Índice do primeiro cliente quando a fila contém elementos.
    int quantidade; // Distingue fila vazia, parcialmente ocupada e cheia.
} Fila; // A fila tem sua própria estrutura, separada dos dados do livro.

typedef struct Cliente { // Nomeia a estrutura para que um nó possa apontar para outro.
    int codigo; // Identificador positivo e único no cadastro de clientes.
    char dados[TAM_TEXTO]; // Guarda nome e informações pessoais numa linha.
    int livroEmprestado; // Guarda o código do empréstimo ativo ou SEM_EMPRESTIMO.
    struct Cliente *prox; // Aponta para o próximo cliente ou NULL no último nó.
} Cliente; // Cada nó guarda os dados de um cliente inteiro.

typedef struct Livro { // Nomeia a estrutura para encadear os livros por ponteiros.
    int codigo; // Identificador positivo e único no catálogo.
    char descricao[TAM_TEXTO]; // Guarda título, autor, ano e tema numa linha.
    int estoque; // Conta somente os exemplares disponíveis.
    Fila espera; // Cada livro controla a sua própria ordem de reservas.
    struct Livro *prox; // Aponta para o próximo livro ou NULL no último nó.
} Livro; // Cada nó guarda um título e sua fila de reservas.

typedef enum { // Define os eventos registrados no histórico.
    CADASTRO_CLIENTE, // Guarda o código do novo cliente.
    CADASTRO_LIVRO, // Guarda o código do novo livro.
    EMPRESTIMO, // Guarda os códigos do cliente e do título emprestado.
    DEVOLUCAO // Guarda os códigos do cliente e do título devolvido.
} Operacao; // Distingue os tipos de evento sem comparar strings.

typedef struct Historico { // Define um nó da pilha dinâmica.
    Operacao tipo; // Identifica o que aconteceu.
    int cliente; // Guarda o código do cliente, quando o evento usa esse dado.
    int livro; // Guarda o código do livro, quando o evento usa esse dado.
    struct Historico *prox; // Aponta para o evento imediatamente anterior.
} Historico; // Cada nó guarda uma operação concluída.

typedef struct { // Reúne os ponteiros para as estruturas da sessão.
    Cliente *clientes; // Aponta para o primeiro cliente ou NULL se a lista está vazia.
    Livro *livros; // Aponta para o primeiro livro ou NULL se a lista está vazia.
    Historico *topo; // Aponta para a operação mais recente ou NULL se a pilha está vazia.
} Biblioteca; // Uma instância guarda todo o estado da sessão.

static int empilharHistorico(Biblioteca *biblioteca, Operacao tipo, int cliente, int livro) { // Prepara o registro antes de efetivar a operação.
    Historico *novo = malloc(sizeof *novo); // Reserva memória para mais um nó da pilha.
    if (novo == NULL) { // Verifica se o sistema conseguiu reservar memória.
        puts("Memoria insuficiente para registrar a operacao."); // Explica por que a operação será cancelada.
        return 0; // Permite que a função chamadora preserve o estado anterior.
    } // Encerra o tratamento de falha de alocação.
    novo->tipo = tipo; // Guarda qual operação será efetivada.
    novo->cliente = cliente; // Copia o código do cliente, ou zero se o campo não se aplica.
    novo->livro = livro; // Copia o código do livro, ou zero se o campo não se aplica.
    novo->prox = biblioteca->topo; // Liga o novo registro ao antigo topo.
    biblioteca->topo = novo; // Coloca o evento mais recente no início da pilha.
    return 1; // Agora a função chamadora pode concluir a alteração já validada.
} // Encerra a inserção no topo da pilha.

static void mostrarHistorico(const Biblioteca *biblioteca) { // Exibe os eventos do mais recente para o mais antigo.
    if (biblioteca->topo == NULL) { // Detecta que nenhuma operação foi registrada.
        puts("Historico vazio."); // Explica por que não há eventos para mostrar.
        return; // Volta ao menu sem percorrer a pilha vazia.
    } // Encerra a verificação de pilha vazia.
    puts("Historico (mais recente primeiro):"); // Identifica a ordem de leitura da pilha.
    for (const Historico *atual = biblioteca->topo; atual != NULL; atual = atual->prox) { // Usa um ponteiro local para preservar o topo.
        switch (atual->tipo) { // Escolhe os dados a exibir para cada tipo de operação.
            case CADASTRO_CLIENTE: // Trata o evento de inclusão de cliente.
                printf("Cadastro de cliente - codigo %d\n", atual->cliente); // Exibe o identificador cadastrado.
                break; // Encerra o tratamento deste evento.
            case CADASTRO_LIVRO: // Trata o evento de inclusão de livro.
                printf("Cadastro de livro - codigo %d\n", atual->livro); // Exibe o identificador do novo título.
                break; // Encerra o tratamento deste evento.
            case EMPRESTIMO: // Trata o empréstimo concluído com sucesso.
                printf("Emprestimo - cliente %d - livro %d\n", atual->cliente, atual->livro); // Mostra quem recebeu qual título.
                break; // Encerra o tratamento deste evento.
            case DEVOLUCAO: // Trata a devolução concluída com sucesso.
                printf("Devolucao - cliente %d - livro %d\n", atual->cliente, atual->livro); // Mostra quem devolveu qual título.
                break; // Encerra o tratamento deste evento.
        } // Encerra a escolha da mensagem.
    } // Encerra o percurso quando chegar ao fim da pilha.
} // Encerra a consulta do histórico.

static void liberarBiblioteca(Biblioteca *biblioteca) { // Libera todos os nós ao final da sessão.
    while (biblioteca->clientes != NULL) { // Continua enquanto houver clientes alocados.
        Cliente *atual = biblioteca->clientes; // Guarda o nó que será liberado.
        biblioteca->clientes = atual->prox; // Avança antes de liberar o nó antigo.
        free(atual); // Devolve a memória do cliente ao sistema.
    } // Termina com a lista de clientes vazia.
    while (biblioteca->livros != NULL) { // Continua enquanto houver livros alocados.
        Livro *atual = biblioteca->livros; // Guarda o nó que será liberado.
        biblioteca->livros = atual->prox; // Avança antes de liberar o nó antigo.
        free(atual); // Libera o livro e sua fila, que faz parte do próprio nó.
    } // Termina com o catálogo vazio.
    while (biblioteca->topo != NULL) { // Retira os eventos do topo até esvaziar a pilha.
        Historico *atual = biblioteca->topo; // Guarda o evento mais recente ainda alocado.
        biblioteca->topo = atual->prox; // Faz o evento anterior passar a ser o topo.
        free(atual); // Libera o antigo topo da pilha.
    } // Termina com o histórico vazio.
} // Encerra a limpeza da memória.

static int lerLinha(const char *mensagem, char texto[TAM_TEXTO]) { // Lê um campo textual ou numérico.
    char linha[TAM_TEXTO + 2]; // Inclui espaço extra para capturar a quebra de linha.
    printf("%s", mensagem); // Mostra o campo esperado antes de aguardar a digitação.
    if (!fgets(linha, sizeof linha, stdin)) { // Trata fim de entrada e erro de leitura.
        return 0; // Sinaliza que a função chamadora deve abandonar a leitura.
    } // Encerra o tratamento de fim de entrada.
    size_t tamanho = strcspn(linha, "\r\n"); // Conta os bytes até a quebra de linha ou o fim da string.
    if (tamanho >= TAM_TEXTO) { // Rejeita textos acima do limite antes de copiá-los.
        if (strchr(linha, '\n') == NULL) { // Verifica se ainda há caracteres a descartar.
            int caractere; // Guarda o próximo byte ou o valor especial EOF.
            do { // Consome o restante da entrada longa.
                caractere = getchar(); // Avança até o fim desta linha.
            } while (caractere != '\n' && caractere != EOF); // Preserva a próxima linha de entrada.
        } // Encerra o descarte do excedente.
        puts("Entrada muito longa. Use ate 120 bytes."); // Explica por que a operação foi interrompida.
        return 0; // Mantém os dados da biblioteca intactos.
    } // Encerra a validação do comprimento.
    linha[tamanho] = '\0'; // Troca a quebra de linha pelo terminador de string.
    size_t inicio = strspn(linha, " \t\v\f"); // Pula espaços e tabulações do começo.
    if (linha[inicio] == '\0') { // Detecta uma linha vazia ou composta só de espaços.
        puts("Preencha o campo."); // Solicita uma entrada com conteúdo.
        return 0; // Cancela a operação atual.
    } // Encerra a validação do conteúdo.
    strcpy(texto, linha + inicio); // Copia o texto validado, incluindo o terminador.
    return 1; // Confirma que o destino recebeu uma linha válida.
} // Encerra a leitura de linha.

static int lerInteiro(const char *mensagem, int minimo, int maximo, int *resultado) { // Lê um número dentro do intervalo pedido.
    char texto[TAM_TEXTO]; // Recebe a entrada completa para validar todos os caracteres.
    char *fim; // Recebe o endereço do primeiro caractere que strtol não converteu.
    if (!lerLinha(mensagem, texto)) { // Interrompe a conversão se a leitura falhou.
        return 0; // Deixa o destino numérico intacto.
    } // Encerra o tratamento da leitura inválida.
    errno = 0; // Limpa erros anteriores antes de chamar strtol.
    long numero = strtol(texto, &fim, 10); // Converte um inteiro em base decimal.
    if (fim == texto || errno == ERANGE || numero < minimo || numero > maximo) { // Rejeita ausência de número e estouro do intervalo.
        puts("Numero invalido para este campo."); // Explica que o valor digitado não serve para o campo.
        return 0; // Retorna ao menu sem alterar o cadastro.
    } // Encerra a validação do valor numérico.
    while (isspace((unsigned char)*fim)) { // Aceita espaços depois dos dígitos.
        fim++; // Avança até o próximo caractere ainda não verificado.
    } // Encerra a leitura de espaços finais.
    if (*fim != '\0') { // Detecta letras ou outros símbolos depois do número.
        puts("Digite apenas um numero inteiro."); // Orienta como preencher o campo.
        return 0; // Descarta a entrada parcialmente numérica.
    } // Encerra a validação do fim da linha.
    *resultado = (int)numero; // Escreve no destino apenas após todas as verificações.
    return 1; // Confirma a conversão.
} // Encerra a leitura de inteiro.

static int posicaoFila(const Fila *fila, int deslocamento) { // Traduz uma posição em ordem FIFO para um índice do vetor.
    return (fila->inicio + deslocamento) % MAX_FILA; // O resto faz o índice voltar a zero após a última posição física.
} // Encerra o cálculo do índice circular.

static int contemNaFila(const Fila *fila, int codigo) { // Procura um cliente apenas entre as reservas ativas.
    for (int i = 0; i < fila->quantidade; i++) { // Percorre a fila do primeiro ao último.
        if (fila->codigos[posicaoFila(fila, i)] == codigo) { // Compara o código da reserva com o código procurado.
            return 1; // Informa que o cliente já está esperando.
        } // Encerra a comparação de uma reserva.
    } // Encerra o percurso quando não há mais reservas.
    return 0; // Informa que o código não foi encontrado.
} // Encerra a busca de duplicidade na fila.

static void inserirNaFila(Fila *fila, int codigo) { // Adiciona ao fim depois das validações da reserva.
    fila->codigos[posicaoFila(fila, fila->quantidade)] = codigo; // Usa a primeira posição livre após o último cliente.
    fila->quantidade++; // Inclui a nova posição na contagem ativa.
} // Encerra a inserção FIFO.

static int primeiroDaFila(const Fila *fila) { // Consulta o primeiro código sem mexer na fila.
    if (fila->quantidade == 0) { // Evita acessar uma posição sem reserva ativa.
        return 0; // Usa zero como sinal de fila vazia, pois os códigos são positivos.
    } // Encerra o teste de fila vazia.
    return fila->codigos[fila->inicio]; // Devolve o código com prioridade no atendimento.
} // Encerra a consulta do primeiro cliente.

static void retirarDaFila(Fila *fila) { // Retira somente a reserva que está no início.
    if (fila->quantidade > 0) { // Garante que exista uma reserva a retirar.
        fila->inicio = posicaoFila(fila, 1); // Faz o próximo cliente passar a ocupar o início.
        fila->quantidade--; // A posição antiga deixa de pertencer à parte ativa da fila.
    } // Encerra a retirada, mantendo a fila vazia intacta quando necessário.
} // Encerra a remoção FIFO.

static Cliente *buscarCliente(Biblioteca *biblioteca, int codigo) { // Localiza o nó pelo código cadastrado.
    for (Cliente *atual = biblioteca->clientes; atual != NULL; atual = atual->prox) { // Segue os ponteiros até o último nó.
        if (atual->codigo == codigo) { // Compara o código procurado com o do nó atual.
            return atual; // Entrega o endereço do registro original.
        } // Encerra a comparação deste cliente.
    } // Encerra a busca quando o próximo ponteiro é NULL.
    return NULL; // Indica que o código não existe.
} // Encerra a busca de cliente.

static Livro *buscarLivro(Biblioteca *biblioteca, int codigo) { // Localiza o nó pelo código cadastrado.
    for (Livro *atual = biblioteca->livros; atual != NULL; atual = atual->prox) { // Segue os ponteiros até o último nó.
        if (atual->codigo == codigo) { // Compara o código procurado com o do nó atual.
            return atual; // Entrega o endereço do registro original.
        } // Encerra a comparação deste livro.
    } // Encerra a busca quando o próximo ponteiro é NULL.
    return NULL; // Indica que o código não existe.
} // Encerra a busca de livro.

static void cadastrarCliente(Biblioteca *biblioteca) { // Lê e valida um novo cadastro de cliente.
    Cliente novo = {0}; // Prepara os dados localmente antes de gravá-los.
    if (!lerInteiro("Codigo do cliente: ", 1, INT_MAX, &novo.codigo)) { // Exige um código positivo representável.
        return; // Abandona o cadastro se o código é inválido.
    } // Encerra a leitura do código.
    if (buscarCliente(biblioteca, novo.codigo)) { // Verifica a unicidade no cadastro de clientes.
        puts("Codigo de cliente ja cadastrado."); // Informa o motivo da rejeição.
        return; // Preserva o cadastro anterior.
    } // Encerra a verificação de duplicidade.
    if (!lerLinha("Nome e dados pessoais: ", novo.dados)) { // Lê as informações pessoais em uma única string.
        return; // Mantém o cadastro intacto se o texto for inválido.
    } // Encerra a leitura de dados pessoais.
    novo.livroEmprestado = SEM_EMPRESTIMO; // Todo novo cliente começa sem empréstimo ativo.
    Cliente *no = malloc(sizeof *no); // Reserva espaço para um novo cliente na lista.
    if (no == NULL) { // Detecta falha de alocação antes de alterar a lista.
        puts("Memoria insuficiente para o cadastro."); // Explica por que o cadastro não será gravado.
        return; // Volta ao menu com a lista intacta.
    } // Encerra a verificação da memória reservada.
    if (!empilharHistorico(biblioteca, CADASTRO_CLIENTE, novo.codigo, 0)) { // Exige espaço para registrar o cadastro.
        free(no); // Desfaz a alocação local porque o nó ainda não foi ligado.
        return; // Cancela o cadastro sem deixar um evento incompleto.
    } // Só prossegue quando o histórico puder receber o evento.
    *no = novo; // Copia os dados já validados para a memória dinâmica.
    no->prox = biblioteca->clientes; // Liga o novo nó ao antigo início da lista.
    biblioteca->clientes = no; // Faz o novo cadastro passar a ser o primeiro nó.
    puts("Cliente cadastrado."); // Confirma que o cadastro foi concluído.
} // Encerra o cadastro de cliente.

static void cadastrarLivro(Biblioteca *biblioteca) { // Lê e valida um título do catálogo.
    Livro novo = {0}; // Inicializa a fila própria do livro com início e quantidade iguais a zero.
    if (!lerInteiro("Codigo do livro: ", 1, INT_MAX, &novo.codigo)) { // Exige um código de livro positivo.
        return; // Abandona o cadastro se o código for inválido.
    } // Encerra a leitura do código.
    if (buscarLivro(biblioteca, novo.codigo)) { // Confere se o código já identifica outro livro.
        puts("Codigo de livro ja cadastrado."); // Informa o motivo da rejeição.
        return; // Preserva o livro existente.
    } // Encerra a verificação de duplicidade.
    if (!lerLinha("Titulo; autor; ano; tema: ", novo.descricao)) { // Guarda a descrição combinada do livro.
        return; // Abandona o cadastro se o texto for inválido.
    } // Encerra a leitura da descrição.
    if (!lerInteiro("Exemplares disponiveis: ", 0, INT_MAX, &novo.estoque)) { // Aceita estoque inicial zero ou positivo.
        return; // Impede que um estoque inválido entre no sistema.
    } // Encerra a leitura do estoque.
    Livro *no = malloc(sizeof *no); // Reserva espaço para um novo livro na lista.
    if (no == NULL) { // Detecta falha de alocação antes de alterar a lista.
        puts("Memoria insuficiente para o cadastro."); // Explica por que o cadastro não será gravado.
        return; // Volta ao menu com a lista intacta.
    } // Encerra a verificação da memória reservada.
    if (!empilharHistorico(biblioteca, CADASTRO_LIVRO, 0, novo.codigo)) { // Exige espaço para registrar o cadastro.
        free(no); // Desfaz a alocação local porque o nó ainda não foi ligado.
        return; // Cancela o cadastro sem deixar um evento incompleto.
    } // Só prossegue quando o histórico puder receber o evento.
    *no = novo; // Copia os dados já validados para a memória dinâmica.
    no->prox = biblioteca->livros; // Liga o novo nó ao antigo início da lista.
    biblioteca->livros = no; // Faz o novo cadastro passar a ser o primeiro nó.
    puts("Livro cadastrado."); // Confirma a conclusão do cadastro.
} // Encerra o cadastro de livro.

static void mostrarCliente(const Cliente *cliente) { // Apresenta o cadastro e a situação do empréstimo.
    printf("Cliente %d - %s", cliente->codigo, cliente->dados); // Exibe o código e as informações pessoais.
    if (cliente->livroEmprestado == SEM_EMPRESTIMO) { // Verifica se o cliente está livre.
        puts(" | sem emprestimo"); // Finaliza a linha com o estado sem empréstimo.
    } else { // Trata o caso em que o cliente possui um exemplar.
        printf(" | livro emprestado: %d\n", cliente->livroEmprestado); // Mostra o código do título em posse do cliente.
    } // Encerra a escolha da mensagem de empréstimo.
} // Encerra a exibição de cliente.

static void mostrarLivro(const Livro *livro) { // Apresenta os dados usados na consulta do catálogo.
    printf("Livro %d - %s | estoque: %d | reservas: %d\n", livro->codigo, livro->descricao, livro->estoque, livro->espera.quantidade); // Mostra dados, exemplares disponíveis e tamanho da fila.
} // Encerra a exibição de livro.

static void listarClientes(Biblioteca *biblioteca) { // Mostra os registros da lista em ordem de cadastro mais recente.
    if (biblioteca->clientes == NULL) { // Verifica se a lista ainda está vazia.
        puts("Nenhum cliente cadastrado."); // Informa que ainda não há registros.
    } // Encerra a verificação de lista vazia.
    for (Cliente *atual = biblioteca->clientes; atual != NULL; atual = atual->prox) { // Visita cada nó seguindo o ponteiro prox.
        mostrarCliente(atual); // Mostra os dados do nó atual.
    } // Encerra o percurso ao chegar a NULL.
} // Encerra a listagem de clientes.

static void listarLivros(Biblioteca *biblioteca) { // Mostra os registros da lista em ordem de cadastro mais recente.
    if (biblioteca->livros == NULL) { // Verifica se a lista ainda está vazia.
        puts("Nenhum livro cadastrado."); // Informa que ainda não há registros.
    } // Encerra a verificação de lista vazia.
    for (Livro *atual = biblioteca->livros; atual != NULL; atual = atual->prox) { // Visita cada nó seguindo o ponteiro prox.
        mostrarLivro(atual); // Mostra os dados do nó atual.
    } // Encerra o percurso ao chegar a NULL.
} // Encerra a listagem de livros.

static Cliente *lerCliente(Biblioteca *biblioteca) { // Solicita um código e localiza o cliente no cadastro.
    int codigo; // Recebe o identificador digitado.
    if (!lerInteiro("Codigo do cliente: ", 1, INT_MAX, &codigo)) { // Valida o código antes da busca.
        return NULL; // Sinaliza que não há cliente válido para a operação.
    } // Encerra a leitura do código.
    Cliente *cliente = buscarCliente(biblioteca, codigo); // Procura o cliente original pelo identificador.
    if (cliente == NULL) { // Trata um código válido que ainda não foi cadastrado.
        puts("Cliente nao encontrado."); // Informa por que a operação não pode avançar.
    } // Encerra o tratamento do código inexistente.
    return cliente; // Entrega o endereço encontrado ou NULL.
} // Encerra a leitura com busca de cliente.

static Livro *lerLivro(Biblioteca *biblioteca) { // Solicita um código e localiza o livro no catálogo.
    int codigo; // Recebe o identificador digitado.
    if (!lerInteiro("Codigo do livro: ", 1, INT_MAX, &codigo)) { // Valida o código antes de acessar o catálogo.
        return NULL; // Sinaliza que não há título válido para a operação.
    } // Encerra a leitura do código.
    Livro *livro = buscarLivro(biblioteca, codigo); // Procura o livro original pelo identificador.
    if (livro == NULL) { // Trata um código que ainda não existe no catálogo.
        puts("Livro nao encontrado."); // Informa por que a operação não pode avançar.
    } // Encerra o tratamento do código inexistente.
    return livro; // Entrega o endereço encontrado ou NULL.
} // Encerra a leitura com busca de livro.

static void oferecerReserva(Livro *livro, const Cliente *cliente) { // Oferece uma vaga de espera para um cliente cadastrado.
    Fila *fila = &livro->espera; // Aponta para a fila original do livro.
    int resposta; // Recebe a confirmação da reserva.
    if (contemNaFila(fila, cliente->codigo)) { // Testa se o cliente já tem uma reserva para o mesmo título.
        puts("Cliente ja esta nesta fila."); // Informa que a posição original será preservada.
        return; // Impede uma segunda entrada do mesmo cliente.
    } // Encerra a verificação de duplicidade.
    if (fila->quantidade == MAX_FILA) { // Compara o total ativo com as posições disponíveis.
        puts("Fila cheia."); // Informa que novos clientes devem aguardar uma vaga.
        return; // Evita sobrescrever uma reserva existente.
    } // Encerra a verificação de capacidade.
    if (lerInteiro("Sem estoque. Entrar na fila? (1 = sim, 0 = nao): ", 0, 1, &resposta) && resposta == 1) { // Só confirma uma escolha válida e afirmativa.
        inserirNaFila(fila, cliente->codigo); // Coloca o cliente depois de todas as reservas ativas.
        puts("Reserva registrada no fim da fila."); // Confirma a posição relativa da nova reserva.
    } // Encerra o tratamento da confirmação.
} // Encerra a oferta de reserva.

static void informarProximo(Biblioteca *biblioteca, const Livro *livro) { // Mostra quem tem prioridade para o título.
    int codigo = primeiroDaFila(&livro->espera); // Obtém o primeiro código sem retirar a reserva.
    if (codigo != 0) { // Só consulta o cadastro se há alguém na fila.
        Cliente *cliente = buscarCliente(biblioteca, codigo); // Localiza os dados do cliente que está no início.
        printf("Proximo da fila: %d - %s\n", cliente->codigo, cliente->dados); // Identifica o próximo atendimento.
    } // Encerra a notificação quando a fila está vazia ou o cliente foi mostrado.
} // Encerra a consulta do próximo atendimento.

static void realizarEmprestimo(Biblioteca *biblioteca) { // Coordena uma tentativa de empréstimo ou uma reserva.
    Cliente *cliente = lerCliente(biblioteca); // Localiza quem solicita o livro.
    if (cliente == NULL) { // Impede empréstimos e reservas para códigos inválidos.
        return; // Volta ao menu sem alterações.
    } // Encerra a validação do cliente.
    Livro *livro = lerLivro(biblioteca); // Localiza o título solicitado.
    if (livro == NULL) { // Impede operações para um título inexistente.
        return; // Volta ao menu sem alterações.
    } // Encerra a validação do livro.
    if (cliente->livroEmprestado == livro->codigo) { // Detecta que o cliente já está com este título.
        puts("Cliente ja possui um exemplar deste livro."); // Explica por que não há novo empréstimo ou reserva.
        return; // Preserva o empréstimo em andamento.
    } // Encerra a validação do empréstimo do mesmo título.
    if (livro->estoque == 0) { // Verifica se o título está indisponível.
        oferecerReserva(livro, cliente); // Permite entrar na espera de um título diferente do que estiver emprestado.
        return; // Encerra a tentativa sem diminuir o estoque.
    } // Encerra o tratamento de estoque zero.
    if (cliente->livroEmprestado != SEM_EMPRESTIMO) { // Aplica o limite de um empréstimo ativo por cliente.
        puts("Cliente ja possui outro livro emprestado."); // Explica a condição para um novo empréstimo.
        return; // Mantém o estoque e a fila como estavam.
    } // Encerra a validação de empréstimo ativo.
    int primeiro = primeiroDaFila(&livro->espera); // Descobre se o exemplar disponível tem atendimento prioritário.
    if (primeiro != 0 && primeiro != cliente->codigo) { // Impede que outro cliente passe na frente da fila.
        informarProximo(biblioteca, livro); // Identifica quem pode realizar o próximo empréstimo.
        return; // Preserva o exemplar disponível e a ordem da fila.
    } // Encerra a validação de prioridade.
    if (!empilharHistorico(biblioteca, EMPRESTIMO, cliente->codigo, livro->codigo)) { // Tenta registrar a operação antes de atualizar livro e cliente.
        return; // Preserva estoque, empréstimo e fila se faltar memória.
    } // A partir daqui a operação pode ser concluída sem outra alocação.
    livro->estoque--; // Retira um exemplar do estoque disponível.
    cliente->livroEmprestado = livro->codigo; // Associa esse exemplar ao cliente original.
    if (primeiro != 0) { // Verifica se o empréstimo está atendendo uma reserva.
        retirarDaFila(&livro->espera); // Remove a primeira reserva somente após efetivar seu empréstimo.
    } // Encerra o atendimento da reserva.
    printf("Emprestimo realizado. Estoque: %d\n", livro->estoque); // Confirma o resultado e o novo estoque.
} // Encerra o fluxo de empréstimo.

static void realizarDevolucao(Biblioteca *biblioteca) { // Confere e encerra um empréstimo ativo.
    Cliente *cliente = lerCliente(biblioteca); // Localiza quem deseja devolver o livro.
    if (cliente == NULL) { // Exige um cadastro válido para a devolução.
        return; // Abandona a operação sem alterar nada.
    } // Encerra a validação do cliente.
    Livro *livro = lerLivro(biblioteca); // Localiza o título que o cliente informou.
    if (livro == NULL) { // Exige um livro válido para atualizar o estoque.
        return; // Abandona a operação sem alterar nada.
    } // Encerra a validação do livro.
    if (cliente->livroEmprestado != livro->codigo) { // Exige que o título coincida com o empréstimo registrado.
        puts("Este livro nao esta emprestado para o cliente."); // Informa o motivo da recusa.
        return; // Mantém o registro e o estoque anteriores.
    } // Encerra a validação do vínculo.
    if (!empilharHistorico(biblioteca, DEVOLUCAO, cliente->codigo, livro->codigo)) { // Tenta registrar a operação antes de atualizar livro e cliente.
        return; // Preserva estoque, empréstimo e fila se faltar memória.
    } // A partir daqui a operação pode ser concluída sem outra alocação.
    livro->estoque++; // Devolve o exemplar ao estoque disponível.
    cliente->livroEmprestado = SEM_EMPRESTIMO; // Libera o cliente para o próximo empréstimo.
    printf("Devolucao realizada. Estoque: %d\n", livro->estoque); // Confirma a devolução e o novo estoque.
    informarProximo(biblioteca, livro); // Mostra a primeira reserva sem efetivar outro empréstimo.
} // Encerra o fluxo de devolução.

static void consultarEmprestimos(Biblioteca *biblioteca) { // Mostra os empréstimos que continuam ativos.
    int encontrou = 0; // Registra se existe algum empréstimo para exibir.
    for (Cliente *cliente = biblioteca->clientes; cliente != NULL; cliente = cliente->prox) { // Percorre todos os nós de clientes.
        if (cliente->livroEmprestado != SEM_EMPRESTIMO) { // Filtra apenas clientes que possuem um exemplar.
            Livro *livro = buscarLivro(biblioteca, cliente->livroEmprestado); // Usa o código registrado para obter a descrição.
            printf("Cliente %d - %s | Livro %d - %s\n", cliente->codigo, cliente->dados, livro->codigo, livro->descricao); // Mostra os dois lados do empréstimo.
            encontrou = 1; // Registra que ao menos uma linha foi exibida.
        } // Encerra o tratamento de um empréstimo ativo.
    } // Encerra a busca de empréstimos pelos clientes.
    if (!encontrou) { // Trata o caso em que todos os clientes estão livres.
        puts("Nenhum emprestimo ativo."); // Informa que a consulta não tem registros.
    } // Encerra o tratamento da consulta vazia.
} // Encerra a consulta de empréstimos.

static void consultarFila(Biblioteca *biblioteca) { // Exibe a fila de espera de um livro em ordem FIFO.
    Livro *livro = lerLivro(biblioteca); // Localiza o livro cuja fila será exibida.
    if (livro == NULL) { // Impede acesso a uma fila inexistente.
        return; // Retorna ao menu se o livro não for encontrado.
    } // Encerra a validação do livro.
    const Fila *fila = &livro->espera; // Acessa a fila para leitura, preservando seus campos.
    if (fila->quantidade == 0) { // Identifica o caso sem reservas ativas.
        puts("Fila vazia."); // Exibe o estado da fila.
        return; // Evita percorrer posições livres ou antigas.
    } // Encerra o tratamento da fila vazia.
    puts("Fila (inicio ao fim):"); // Indica que a listagem segue a ordem de atendimento.
    for (int i = 0; i < fila->quantidade; i++) { // Avança por cada reserva ativa em ordem lógica.
        int codigo = fila->codigos[posicaoFila(fila, i)]; // Recupera o código na posição circular correspondente.
        Cliente *cliente = buscarCliente(biblioteca, codigo); // Recupera o nome do cliente associado à reserva.
        printf("%d. %d - %s\n", i + 1, cliente->codigo, cliente->dados); // Mostra a posição e identifica o cliente.
    } // Encerra o percurso quando todas as reservas foram exibidas.
} // Encerra a consulta da fila.

static void mostrarMenu(void) { // Apresenta as operações disponíveis nesta versão.
    puts("\n=== Biblioteca V8 ==="); // Identifica a versão executada.
    puts("1 - Cadastrar cliente"); // Inclui um cliente no cadastro.
    puts("2 - Cadastrar livro"); // Inclui um título no catálogo.
    puts("3 - Listar clientes"); // Exibe os cadastros de clientes.
    puts("4 - Listar livros"); // Exibe os títulos e seus estoques.
    puts("5 - Buscar cliente"); // Consulta um cliente pelo código.
    puts("6 - Buscar livro"); // Consulta um livro pelo código.
    puts("7 - Realizar emprestimo ou reservar"); // Oferece espera quando o estoque é zero.
    puts("8 - Realizar devolucao"); // Reintegra um exemplar ao estoque.
    puts("9 - Consultar emprestimos"); // Exibe os vínculos ativos.
    puts("10 - Exibir historico"); // Percorre a pilha do topo à base.
    puts("11 - Consultar fila de espera"); // Exibe as reservas de um título.
    puts("0 - Sair"); // Indica como encerrar a sessão.
} // Encerra a apresentação do menu.

int main(void) { // Inicia a execução pelo menu da biblioteca.
    Biblioteca biblioteca = {0}; // Começa com os ponteiros de início e topo iguais a NULL.
    int opcao = -1; // Usa um valor inicial diferente da opção de saída.
    while (opcao != 0 && !feof(stdin) && !ferror(stdin)) { // Repete até sair pelo menu ou terminar a entrada.
        mostrarMenu(); // Reapresenta as opções depois de cada operação.
        if (!lerInteiro("Opcao: ", 0, 11, &opcao)) { // Valida o número antes de selecionar a operação.
            continue; // Retorna ao início do laço após uma entrada inválida.
        } // Encerra a validação da opção.
        switch (opcao) { // Escolhe a função correspondente ao número digitado.
            case 1: cadastrarCliente(&biblioteca); break; // Encaminha para o cadastro de cliente.
            case 2: cadastrarLivro(&biblioteca); break; // Encaminha para o cadastro de livro.
            case 3: listarClientes(&biblioteca); break; // Encaminha para a listagem dos clientes.
            case 4: listarLivros(&biblioteca); break; // Encaminha para a listagem do catálogo.
            case 5: { // Abre um bloco para a variável local que recebe a busca de cliente.
                Cliente *cliente = lerCliente(&biblioteca); // Lê e procura o código na lista de clientes.
                if (cliente != NULL) { // Exibe dados somente quando a busca tem sucesso.
                    mostrarCliente(cliente); // Mostra o cadastro encontrado.
                } // Encerra o tratamento de um cliente encontrado.
                break; // Retorna ao menu após a consulta.
            } // Encerra o bloco da busca de cliente.
            case 6: { // Abre um bloco para a variável local que recebe a busca de livro.
                Livro *livro = lerLivro(&biblioteca); // Lê e procura o código no catálogo.
                if (livro != NULL) { // Exibe dados somente quando o livro existe.
                    mostrarLivro(livro); // Mostra o título encontrado.
                } // Encerra o tratamento de um livro encontrado.
                break; // Retorna ao menu após a consulta.
            } // Encerra o bloco da busca de livro.
            case 7: realizarEmprestimo(&biblioteca); break; // Encaminha para empréstimo ou reserva.
            case 8: realizarDevolucao(&biblioteca); break; // Encaminha para devolução.
            case 9: consultarEmprestimos(&biblioteca); break; // Encaminha para a consulta dos empréstimos.
            case 10: mostrarHistorico(&biblioteca); break; // Encaminha para a leitura da pilha.
            case 11: consultarFila(&biblioteca); break; // Encaminha para a consulta da fila.
            case 0: break; // Deixa o laço terminar na próxima verificação.
        } // Encerra a escolha da operação.
    } // Encerra a repetição do menu.
    liberarBiblioteca(&biblioteca); // Libera listas e histórico tanto na saída pelo menu quanto no fim da entrada.
    puts("Sessao encerrada."); // Confirma a saída ao final da sessão.
    return 0; // Informa ao sistema operacional que a execução foi concluída.
} // Encerra a função principal.

# desktop-settings Specification

## Purpose

Reunir as configurações e informações do GameNode Desktop num modal com navegação por tópicos. Os tópicos são Conta e sincronização, Lojas, Jogos DRM-free, Backups, Geral, Ferramentas, Plugins e Sobre. Cada tópico tem um painel próprio, com aplicação previsível das mudanças, acesso por teclado e o mesmo sistema visual do restante do aplicativo.

## Requirements

### Requirement: Configurações abrem como modal sobre a janela
O aplicativo SHALL abrir as configurações num modal centralizado sobre a janela principal, com overlay escurecido, sem substituir a área de conteúdo. O modal SHALL abrir pelo item Settings da barra lateral, pelo item Settings do menu do app e pelo atalho `Ctrl+,`, sempre no tópico Conta e sincronização. Enquanto estiver aberto, o conteúdo atrás dele SHALL ficar visível e inerte: não recebe foco nem cliques.

#### Scenario: Abrir pela barra lateral
- **WHEN** o usuário ativa Settings na barra lateral com a biblioteca aberta
- **THEN** o modal de configurações aparece sobre a biblioteca, que continua visível sob o overlay
- **AND** nenhum controle da biblioteca recebe foco ou cliques até o modal fechar

#### Scenario: Abrir pelo atalho
- **WHEN** a janela principal tem foco, nenhum outro diálogo está aberto e o usuário pressiona `Ctrl+,`
- **THEN** o modal de configurações abre em Conta e sincronização

#### Scenario: Trocar de tópico com o modal aberto
- **WHEN** o modal está aberto em Lojas e o usuário pressiona `Ctrl+,`
- **THEN** o painel Conta e sincronização é exibido

#### Scenario: Sem sessão
- **WHEN** o aplicativo não tem sessão e o usuário abre Settings
- **THEN** o modal abre normalmente sobre a biblioteca sem conta e todos os tópicos estão disponíveis

### Requirement: Fechar o modal
O modal SHALL fechar pelo botão de fechar na barra de título, pela tecla `Esc` e por clique no overlay fora do modal. A barra de título SHALL mostrar a dica `Esc` como texto decorativo, sem ser um controle. Ao fechar, a biblioteca atrás do modal volta a receber foco e cliques. Se houver alterações não salvas, fechar SHALL abrir a confirmação de descarte.

#### Scenario: Fechar com Esc
- **WHEN** o modal está aberto sem alterações pendentes nem diálogo interno e o usuário pressiona `Esc`
- **THEN** o modal fecha e a biblioteca volta a receber cliques

#### Scenario: Clique dentro do modal
- **WHEN** o usuário clica numa área vazia dentro do modal
- **THEN** o modal continua aberto

#### Scenario: Esc com um diálogo sobre o modal
- **WHEN** os avisos de licença estão abertos sobre o modal e o usuário pressiona `Esc`
- **THEN** só os avisos fecham e o modal continua aberto no painel Sobre

### Requirement: Navegação por tópicos
A navegação lateral SHALL listar os tópicos em três grupos rotulados, nesta ordem: Conta (Conta e sincronização); Biblioteca (Lojas, Jogos DRM-free, Compatibilidade, Overlay, Emuladores, Backups); Aplicativo (Geral, Big Picture, Ferramentas, Plugins, Sobre). Compatibilidade, o painel do Proton, SHALL aparecer só no Linux. Overlay SHALL configurar o MangoHud no Linux e o RTSS no Windows. Cada tópico SHALL ter ícone e rótulo, e exatamente um SHALL aparecer selecionado. O rodapé SHALL mostrar "GameNode Desktop" e a versão instalada.

#### Scenario: Grupos da navegação
- **WHEN** o usuário abre as configurações
- **THEN** a navegação mostra os rótulos Conta, Biblioteca e Aplicativo com seus tópicos na ordem definida, e o rodapé mostra "GameNode Desktop" e a versão instalada

#### Scenario: Trocar de tópico
- **WHEN** o usuário seleciona Jogos DRM-free, Plugins, Backups ou Ferramentas na navegação lateral
- **THEN** o tópico escolhido aparece selecionado, o painel mostra seu título e descrição, e o conteúdo começa no topo

#### Scenario: Quantidade de plugins
- **WHEN** o aplicativo tem quatro plugins declarados para esta plataforma
- **THEN** o tópico Plugins mostra a quantidade ao lado do rótulo

#### Scenario: Tópico que dura só nesta execução
- **WHEN** o usuário fecha o modal em Sobre e o reabre sem reiniciar o aplicativo
- **THEN** o modal abre em Conta e sincronização

#### Scenario: Tópicos de cada sistema
- **WHEN** o usuário abre as configurações no Windows
- **THEN** a navegação mostra Overlay, e não mostra Compatibilidade

### Requirement: Tópicos sem suporte nesta plataforma
Os tópicos Jogos DRM-free e Backups SHALL continuar listados em qualquer sistema. Em sistema sem suporte a jogos DRM-free ou a backups de saves, o painel SHALL explicar que o recurso existe na versão para Windows, sem controles de pasta, de destino ou de espaço. As cópias dos dados do GameNode SHALL aparecer em Backups em qualquer sistema.

#### Scenario: Jogos DRM-free no Linux
- **WHEN** o usuário abre Jogos DRM-free num sistema sem suporte
- **THEN** o painel mostra a pílula "Indisponível neste sistema" e nenhum controle de pastas

#### Scenario: Backups no Linux
- **WHEN** o usuário abre Backups num sistema sem suporte
- **THEN** o painel mostra o cartão Dados do GameNode, a pílula "Indisponível neste sistema" para os saves e nenhum controle de backup de saves

### Requirement: Busca nas configurações
A navegação SHALL ter um campo "Buscar configurações". O texto digitado SHALL filtrar os tópicos pelos títulos, descrições e rótulos de configuração, sem diferenciar maiúsculas nem acentos, e SHALL abrir o primeiro tópico correspondente. As linhas correspondentes SHALL ficar destacadas no painel.

#### Scenario: Buscar uma configuração
- **WHEN** o usuário digita "bandeja" na busca
- **THEN** a navegação mostra só Geral, o painel Geral é exibido, e as linhas sobre a bandeja ficam destacadas

#### Scenario: Busca sem resultado
- **WHEN** o usuário digita um texto que não corresponde a nenhuma configuração
- **THEN** a navegação mostra "Nenhuma configuração encontrada" e o painel atual continua exibido

#### Scenario: Limpar a busca
- **WHEN** o usuário apaga o texto da busca
- **THEN** todos os tópicos voltam a aparecer e o tópico selecionado continua selecionado

### Requirement: Painel Conta
O painel Conta e sincronização SHALL mostrar o estado da conta: avatar ou um marcador, nome de exibição, o método de armazenamento da sessão, o indicador Conectado ou Offline, Abrir perfil e Sair quando há sessão. Offline ou com mudanças pendentes, SHALL mostrar quantas mudanças esperam pelo GameNode e, offline, Tentar agora. Sem sessão, SHALL mostrar "Sem sessão" e os botões de entrar pelo navegador com GameNode via Google, Discord e Twitter.

#### Scenario: Conta conectada
- **WHEN** há sessão válida e o usuário abre Conta e sincronização
- **THEN** o painel mostra a identidade conectada, o método de armazenamento da sessão, Abrir perfil e Sair

#### Scenario: Mudanças pendentes
- **WHEN** o GameNode não responde e duas mudanças esperam
- **THEN** o painel mostra Offline, duas mudanças pendentes e Tentar agora

#### Scenario: Sem sessão
- **WHEN** não há sessão e o usuário abre Conta e sincronização
- **THEN** o painel oferece entrar pelo navegador com Google, Discord ou Twitter e não oferece Sair nem Sincronizar agora

#### Scenario: Sair pela conta
- **WHEN** o usuário ativa Sair no painel Conta e sincronização
- **THEN** a saída ocorre como pelo menu do app, e o painel passa a mostrar o estado sem sessão

#### Scenario: Abrir perfil
- **WHEN** o usuário ativa Abrir perfil
- **THEN** a página do usuário no GameNode abre no navegador do sistema e o modal continua aberto

### Requirement: Sincronização no painel Conta
O painel SHALL mostrar o interruptor "Sync with GameNode", a fonte do tempo de jogo (Loja/Interno), a última sincronização com o botão Sincronizar agora, e a lista do que é e do que não é enviado, conforme `desktop-sync`. O botão Sincronizar agora SHALL ficar indisponível sem sessão, com a sincronização desligada ou com a biblioteca não verificada.

#### Scenario: Trocar fonte de tempo de jogo
- **WHEN** o usuário escolhe Interno na fonte de tempo de jogo
- **THEN** a escolha é aplicada e persistida imediatamente

#### Scenario: O que é sincronizado
- **WHEN** o usuário abre Conta e sincronização
- **THEN** o painel lista como enviados o tempo de jogo e a última sessão, o tempo total de jogos sem contador da loja, e o status e as coleções escolhidos
- **AND** lista como não enviados as sessões de jogo individuais, os arquivos de save, e os caminhos e executáveis locais

#### Scenario: Falha ao sincronizar
- **WHEN** a última sincronização do tempo de jogo falhou
- **THEN** o painel mostra um aviso de que os dados locais foram preservados

#### Scenario: Sincronizar agora
- **WHEN** a conta está conectada, a sincronização está ligada e o usuário ativa Sincronizar agora
- **THEN** o botão indica progresso e a última sincronização é atualizada ao terminar

### Requirement: Painel Lojas
O painel Lojas SHALL mostrar um cartão para cada loja que o plugin declara com conta, um cartão de armazenamento de credenciais e um grupo "Detectadas neste PC" com cada loja que esta plataforma escaneia. O grupo SHALL oferecer Reescanear e Mostrar jogos ocultos, e SHALL mostrar cada loja com o resultado do último escaneamento: detectada, não encontrada ou falha.

#### Scenario: Loja encontrada
- **WHEN** o último escaneamento encontra uma loja em `C:\Program Files (x86)\Steam` com 4 pastas de biblioteca
- **THEN** "Detectadas neste PC" mostra a loja com esse caminho, "4 bibliotecas" e o estado detectada

#### Scenario: Loja não encontrada
- **WHEN** o escaneamento não encontra uma loja que esta plataforma escaneia
- **THEN** a linha dessa loja mostra o estado não encontrada

#### Scenario: Falha de escaneamento de uma loja
- **WHEN** o último escaneamento de uma loja falhou
- **THEN** a linha dessa loja mostra o estado de falha, e as demais lojas mantêm suas informações

#### Scenario: Reescanear
- **WHEN** o usuário ativa Reescanear no grupo "Detectadas neste PC"
- **THEN** a biblioteca é reescaneada em segundo plano, o botão indica progresso, e as contagens são atualizadas ao terminar

#### Scenario: Mostrar jogos ocultos
- **WHEN** o usuário ativa Mostrar jogos ocultos
- **THEN** os jogos ocultos e retirados da biblioteca voltam a ser considerados

#### Scenario: Armazenamento de credenciais
- **WHEN** o usuário abre Lojas no Windows
- **THEN** o cartão de armazenamento mostra "Gerenciador de Credenciais do Windows" com o estado disponível ou indisponível

### Requirement: Cartão de conta de loja
O painel Lojas SHALL mostrar um cartão próprio para cada loja com conta. O cartão SHALL apresentar, com texto e ícone, o nome da loja, o estado da conexão, a identidade conectada e a última sincronização quando houver, e as contagens de jogos na biblioteca, compartilhados e instalados neste PC.

#### Scenario: Conta conectada
- **WHEN** a conta de uma loja está conectada como "cassi" com 312 jogos próprios, 8 compartilhados e 18 instalados
- **THEN** o cartão mostra a identidade, a última sincronização e as três contagens

#### Scenario: Sem conta
- **WHEN** nenhuma conta da loja está conectada
- **THEN** o cartão mostra o estado não conectada e explica que entrar inclui os jogos que não estão instalados

#### Scenario: Sessão expirada
- **WHEN** a sessão da loja expirou
- **THEN** o cartão mostra o estado expirado com destaque de atenção, explica que a biblioteca salva continua sendo exibida com a quantidade de jogos e que os jogos instalados continuam funcionando

#### Scenario: Loja inalcançável
- **WHEN** a loja não pode ser alcançada
- **THEN** o cartão mostra o estado de conexão e explica que a biblioteca salva continua sendo exibida

#### Scenario: Credencial ilegível
- **WHEN** a credencial salva não pode ser lida ou o keyring está bloqueado
- **THEN** o cartão oferece Tentar de novo, Entrar de novo e Remover login salvo, com uma explicação acionável

#### Scenario: Falha ao salvar a credencial
- **WHEN** a conta conecta mas a credencial não pode ser salva
- **THEN** o cartão mostra a conta conectada e avisa que ela não será restaurada ao reiniciar

#### Scenario: Sem sessão do GameNode
- **WHEN** o usuário abre Lojas sem sessão do GameNode
- **THEN** os cartões das lojas aparecem e permitem verificar ou conectar a conta normalmente

### Requirement: Jogos compartilhados no cartão da loja
Quando o plugin da loja declara jogos compartilhados, o cartão SHALL mostrar a contagem de compartilhados com o rótulo declarado, como `Steam Family`, o interruptor "Incluir jogos compartilhados" definido em `desktop-library`, e um aviso não bloqueante quando a sincronização dos compartilhados falhar. Loja sem acesso compartilhado SHALL NOT mostrar contagem, aviso nem interruptor.

#### Scenario: Falha do catálogo compartilhado
- **WHEN** a sincronização dos jogos compartilhados falha e a dos jogos próprios sincroniza
- **THEN** o cartão mostra as contagens atualizadas e um aviso não bloqueante que nomeia `Steam Family`

#### Scenario: Loja sem acesso compartilhado
- **WHEN** a conta de uma loja sem acesso compartilhado está conectada com jogos próprios
- **THEN** o cartão mostra as contagens de próprios e instalados e não mostra contagem, aviso nem interruptor de compartilhados

#### Scenario: Excluir compartilhados
- **WHEN** o usuário desliga "Incluir jogos compartilhados"
- **THEN** os jogos compartilhados dessa loja saem da biblioteca até o interruptor voltar a ligar

### Requirement: Ações da conta de loja
O cartão SHALL mostrar a ação principal do estado atual como botão e as demais ações aplicáveis num menu "Mais ações": Entrar quando não houver conta; Trazer a janela para frente e Cancelar enquanto a janela de login estiver aberta; Sincronizar agora quando conectada; Entrar de novo quando expirada; Tentar de novo quando inalcançável; Remover login salvo quando a credencial não puder ser lida ou a sessão tiver expirado; e Sair quando houver credencial.

#### Scenario: Entrar
- **WHEN** o usuário ativa Entrar numa loja
- **THEN** a janela de login da loja abre e o cartão mostra que aguarda a conclusão

#### Scenario: Trazer a janela para frente
- **WHEN** a janela de login está atrás de outra janela e o usuário ativa Trazer para frente
- **THEN** a janela de login recebe o foco sem perder o estado da tentativa

#### Scenario: Cancelar a espera
- **WHEN** o usuário ativa Cancelar enquanto a janela de login está aberta
- **THEN** a janela fecha, nenhuma credencial é salva e o cartão volta ao estado anterior

#### Scenario: Remover login salvo de uma conta expirada
- **WHEN** a sessão de uma loja expirou e o usuário ativa Remover login salvo
- **THEN** a credencial salva é apagada, o cartão volta ao estado sem conta e os jogos instalados continuam na biblioteca

#### Scenario: Sair
- **WHEN** o usuário abre "Mais ações" numa conta conectada e ativa Sair
- **THEN** a conta é desconectada, o cartão volta ao estado sem conta e os jogos instalados continuam na biblioteca

### Requirement: Aviso de credencial em arquivo privado
Quando a credencial de uma loja for armazenada no arquivo privado de fallback do Linux, o cartão de armazenamento SHALL avisar que o arquivo é legível apenas pelo usuário atual e NÃO é criptografado, e SHALL recomendar a instalação de um keyring.

#### Scenario: Linux sem Secret Service
- **WHEN** o sistema não tem Secret Service e o usuário abre Lojas
- **THEN** o cartão de armazenamento informa que as credenciais ficam num arquivo privado não criptografado

#### Scenario: Keyring disponível
- **WHEN** a credencial está no Windows Credential Manager ou no Secret Service
- **THEN** o aviso de texto não criptografado não aparece

### Requirement: Indicador de atenção no tópico Lojas
A navegação do modal SHALL mostrar um indicador de atenção no tópico Lojas quando a conta de uma loja precisar de nova autenticação, tiver credencial ilegível ou não tiver conseguido salvar a credencial. O indicador SHALL ter nome acessível e NÃO SHALL depender apenas de cor.

#### Scenario: Sessão expirada
- **WHEN** a conta de uma loja expira e o usuário abre as configurações em outro tópico
- **THEN** Lojas mostra um indicador de atenção com nome acessível

#### Scenario: Conta recuperada
- **WHEN** a conta volta a funcionar
- **THEN** o indicador desaparece sem reabrir o modal

#### Scenario: Conta desconectada
- **WHEN** o usuário sai da loja
- **THEN** o indicador desaparece

### Requirement: Painel Plugins
O tópico Plugins SHALL mostrar um cartão para cada plugin declarado para esta plataforma: ícone, nome, versão, origem (Oficial ou Comunidade), selo de chave de teste quando houver, identificador copiável, estado, e o botão Parar ou Iniciar. Um plugin que falhou SHALL oferecer Iniciar de novo. O painel SHALL filtrar por Todos, Oficiais e Comunidade, com contagens.

#### Scenario: Parar um plugin
- **WHEN** o usuário ativa Parar na Steam
- **THEN** o cartão mostra Parada com Iniciar, a biblioteca continua mostrando os jogos salvos da Steam, e as ações de conta e sincronização da Steam ficam indisponíveis até Iniciar

#### Scenario: Iniciar um plugin
- **WHEN** o usuário ativa Iniciar num plugin parado
- **THEN** o cartão mostra que ele está ativo, e a conta da loja é restaurada

#### Scenario: Plugin que falhou
- **WHEN** um plugin falhou ao iniciar ou parou várias vezes
- **THEN** o cartão mostra Falhou, a razão, e o botão Iniciar de novo

#### Scenario: Copiar identificador
- **WHEN** o usuário ativa o identificador de um cartão
- **THEN** o identificador é copiado e um toast confirma a cópia

#### Scenario: Filtrar por origem
- **WHEN** o usuário escolhe Comunidade no filtro
- **THEN** só os plugins da comunidade aparecem, com a contagem no rótulo do filtro

#### Scenario: Plataforma sem plugins
- **WHEN** nenhum plugin declara esta plataforma
- **THEN** o painel mostra "Nenhum plugin disponível para esta plataforma" e nenhum cartão

### Requirement: Estado e permissões no cartão do plugin
O cartão SHALL mostrar o estado Sessão ativa, Parada, Falhou, Incompatível, Ausente, Indisponível, Precisa de login ou Trabalhando. Quando a permissão obrigatória de um plugin da comunidade estiver desligada, o cartão SHALL dizer por que ele está parado. O rodapé do cartão SHALL resumir as permissões e o acesso nativo ao sistema, com Detalhes para abrir o resto.

#### Scenario: Sessão da loja expirada
- **WHEN** a sessão da loja de um plugin expirou
- **THEN** o cartão tem destaque de atenção e uma faixa que leva ao tópico Lojas

#### Scenario: Permissão obrigatória desligada
- **WHEN** um plugin da comunidade está ligado, parado e com uma permissão obrigatória desligada
- **THEN** o cartão explica que o plugin está parado por causa da permissão

#### Scenario: Acesso nativo
- **WHEN** um plugin declara acesso nativo a arquivos e à rede
- **THEN** o rodapé do cartão mostra as pílulas Arquivos e Rede

### Requirement: Detalhes de um plugin
Detalhes SHALL mostrar a descrição, quem publicou, a chave, o conjunto de que veio, a licença, o link do código-fonte, as permissões da API com motivo, risco e limites, o que o usuário liberou com Retirar, e o acesso nativo ao sistema. Para plugin da comunidade, cada permissão opcional SHALL ter um interruptor.

#### Scenario: Ler os detalhes
- **WHEN** o usuário ativa Detalhes num plugin
- **THEN** o cartão mostra os dados de publicação, as permissões com motivo e risco, e o que o usuário liberou

#### Scenario: Desligar uma permissão opcional
- **WHEN** o usuário desliga uma permissão opcional de um plugin da comunidade
- **THEN** as chamadas que dependem dela passam a ser recusadas e as outras continuam funcionando

#### Scenario: Retirar o que foi liberado
- **WHEN** o usuário ativa Retirar numa pasta liberada
- **THEN** a permissão de usar aquela pasta é retirada do plugin

### Requirement: Ações nos detalhes de um plugin
Os detalhes SHALL oferecer as ações que o plugin declara e o que o usuário pode fazer com ele: Configurações quando tem formulário, Abrir a janela quando tem janela própria, Procurar atualização ou Atualizar para a versão, Voltar para a versão anterior quando existe uma guardada, e Remover para plugin da comunidade.

#### Scenario: Atualizar
- **WHEN** o plugin tem uma versão nova e o usuário ativa Atualizar
- **THEN** a revisão da nova versão abre com as permissões dela antes de instalar

#### Scenario: Voltar de versão
- **WHEN** o usuário ativa Voltar para a versão anterior
- **THEN** a versão anterior volta a ser a instalada e o cartão mostra essa versão

#### Scenario: Plugin oficial
- **WHEN** o usuário abre os detalhes de um plugin oficial
- **THEN** o cartão não oferece Remover

### Requirement: Importar um plugin
O painel SHALL ter um cartão "Adicionar um plugin" com Importar plugin…, que lê um arquivo `.gnplugin` ou `.gnbundle` e abre a revisão antes de instalar qualquer coisa. A importação SHALL exigir sessão do GameNode; sem sessão, o cartão SHALL explicar que é preciso entrar.

#### Scenario: Importar sem sessão
- **WHEN** o usuário abre Plugins sem sessão do GameNode
- **THEN** o cartão de importação explica que é preciso entrar e o botão fica indisponível

#### Scenario: Ler um arquivo
- **WHEN** o usuário escolhe um pacote válido
- **THEN** a revisão abre com o que o pacote pede antes de instalar

#### Scenario: Pacote inválido
- **WHEN** o arquivo escolhido não é um pacote válido
- **THEN** a revisão explica o problema e não oferece instalar

### Requirement: Revisão de um pacote
A revisão SHALL mostrar, para cada parte, nome, versão instalada e nova, tipo (Loja ou Extensão), identificador, descrição, permissões com motivo e risco, acesso nativo e a licença com o texto. A instalação SHALL exigir a confirmação "Confio em quem publicou". Um pacote que não pode ser instalado SHALL explicar o motivo e não oferecer instalar.

#### Scenario: Primeira instalação
- **WHEN** o usuário importa um pacote novo
- **THEN** a revisão lista as partes e permissões, e o botão Instalar espera a confirmação

#### Scenario: Pacote de outra plataforma
- **WHEN** o pacote é de outro sistema ou usa uma versão de mensagens incompatível
- **THEN** a revisão explica o motivo e não oferece instalar

#### Scenario: Chave de teste
- **WHEN** o pacote foi assinado com uma chave de desenvolvimento
- **THEN** a revisão mostra um aviso de chave de teste

#### Scenario: Conjunto de plugins
- **WHEN** o pacote é um conjunto de dois plugins
- **THEN** a revisão mostra as duas partes e uma única instalação cobre as duas

### Requirement: Perguntas de um plugin
Quando um plugin pede uma pasta, um programa, uma forma de abrir um jogo, a restauração de um backup ou uma ferramenta, o aplicativo SHALL abrir um diálogo com o nome do plugin, o motivo declarado e os detalhes, e SHALL oferecer Não permitir e a ação correspondente. Nada SHALL ser liberado sem essa confirmação.

#### Scenario: Pasta
- **WHEN** um plugin pede uma pasta
- **THEN** o diálogo explica que o usuário escolhe a pasta e que o plugin só pode usá-la pelo GameNode

#### Scenario: Abrir um jogo
- **WHEN** um plugin propõe abrir um jogo do jeito dele
- **THEN** o diálogo explica que o GameNode usará esse comando até o usuário retirá-lo nas configurações

#### Scenario: Recusar
- **WHEN** o usuário ativa Não permitir
- **THEN** o plugin recebe a recusa e a biblioteca não muda

### Requirement: Formulário de configuração de um plugin
Quando o plugin declara um formulário, o aplicativo SHALL abrir as configurações dele com os campos de texto, número, interruptor e escolha que o plugin enviar, os valores salvos e a ajuda de cada campo. Um número inválido SHALL marcar o campo. Salvar SHALL enviar os valores ao plugin; um formulário que não pôde ser lido SHALL explicar o problema.

#### Scenario: Salvar os valores
- **WHEN** o usuário altera um campo e ativa Salvar
- **THEN** os valores são enviados ao plugin e o diálogo fecha

#### Scenario: Número inválido
- **WHEN** o usuário digita um texto que não é número num campo de número
- **THEN** o campo mostra o erro e Salvar fica indisponível

#### Scenario: Plugin sem configurações
- **WHEN** o plugin responde que não tem campos
- **THEN** o diálogo informa que o plugin não tem configurações

### Requirement: Remover um plugin
Remover SHALL pedir confirmação com o nome do plugin, ou o nome do conjunto, e SHALL deixar o usuário escolher entre Manter os dados e Apagar os dados. Remover SHALL parar o programa do plugin, apagar os arquivos de todas as versões guardadas e não tocar em outros plugins nem na biblioteca.

#### Scenario: Manter os dados
- **WHEN** o usuário remove um plugin com Manter os dados
- **THEN** o plugin deixa de aparecer e as configurações continuam lá para uma nova instalação

#### Scenario: Apagar os dados
- **WHEN** o usuário remove um plugin com Apagar os dados
- **THEN** os arquivos e os dados do plugin são apagados em todas as contas deste computador

#### Scenario: Plugin de um conjunto
- **WHEN** o usuário remove um plugin que veio num conjunto
- **THEN** o diálogo avisa que todos os plugins do conjunto param e têm os arquivos apagados

### Requirement: Dados do GameNode no painel Backups
O painel Backups SHALL começar com o cartão Dados do GameNode, em qualquer sistema. O cartão SHALL mostrar a última cópia dos dados do próprio aplicativo e oferecer Fazer cópia agora, Restaurar uma cópia… e abrir a pasta das cópias, conforme `desktop-data-copies`. Começar com dados vazios… SHALL aparecer só quando os dados não puderem ser lidos.

#### Scenario: Cópias no Linux
- **WHEN** o usuário abre Backups no Linux
- **THEN** o cartão Dados do GameNode funciona como no Windows

#### Scenario: Dados em ordem
- **WHEN** os dados salvos podem ser lidos
- **THEN** o cartão não oferece Começar com dados vazios…

### Requirement: Painel Backups
Com suporte a backups de saves, o painel Backups SHALL expor, num cartão Proteção automática, o backup automático global, a pasta de destino e a quantidade padrão de cópias mantidas por jogo (5, 10, 20 ou 50), e, num cartão Uso do espaço, o total ocupado pelos backups e o espaço e a quantidade de cópias de cada jogo. O painel SHALL explicar que os backups ficam neste PC e que esses controles são independentes de "Sync with GameNode".

#### Scenario: Desativar backup automático
- **WHEN** o usuário desliga o backup automático e ativa Salvar alterações
- **THEN** a preferência é persistida, nenhum novo backup automático roda, e os backups existentes continuam disponíveis

#### Scenario: Alterar destino
- **WHEN** o usuário escolhe ou digita uma nova pasta de destino e ativa Salvar alterações
- **THEN** o novo destino é validado e salvo em segundo plano, e um toast confirma o resultado

#### Scenario: Destino inválido
- **WHEN** o destino informado não pode ser usado
- **THEN** o campo mostra o erro abaixo dele, o destino anterior continua em uso, e a alteração permanece pendente

#### Scenario: Uso do espaço
- **WHEN** existem backups de três jogos
- **THEN** o cartão mostra o total ocupado e, para cada jogo, capa, nome, espaço e quantidade de cópias

### Requirement: Painel Jogos DRM-free
Com suporte a jogos DRM-free, o tópico Jogos DRM-free SHALL listar as pastas monitoradas com o estado de `desktop-drm-free-games`, Verificar e Parar de monitorar por pasta, Adicionar pasta pelo seletor nativo e Verificar tudo agora; as preferências de descoberta; as descobertas ignoradas com Redefinir; e Adicionar a partir do executável.

#### Scenario: Pasta monitorada
- **WHEN** o usuário adiciona uma pasta pelo seletor nativo
- **THEN** a pasta aparece na lista em verificação, instalações reconhecidas são adicionadas automaticamente, descobertas ambíguas aguardam revisão, e a linha mostra a quantidade de jogos ao terminar

#### Scenario: Pasta indisponível
- **WHEN** a unidade de uma pasta monitorada é desconectada
- **THEN** a linha mostra o ícone e o estado Indisponível desde quando, mantém a quantidade de jogos conhecida e não oferece Verificar

#### Scenario: Redefinir descobertas ignoradas
- **WHEN** há 4 descobertas ignoradas e o usuário ativa Redefinir descobertas ignoradas
- **THEN** a contagem passa a zero e as instalações voltam a ser consideradas na próxima verificação

### Requirement: Painel Ferramentas
O painel Ferramentas SHALL listar as ferramentas suportadas, começando por OptiScaler, com resumo, licença, link do código-fonte e em quantos jogos estão instaladas, com Ver jogos. O painel SHALL oferecer as preferências de procurar atualizações automaticamente e de canal padrão (Estável/Nightly), e um cartão Cache de downloads com o espaço total, cada versão em cache e Clear cache.

#### Scenario: Inspecionar e limpar o cache
- **WHEN** o usuário abre Ferramentas após baixar versões e ativa Clear cache
- **THEN** os pacotes em cache são removidos e o tamanho passa a zero, enquanto as instalações ativas nos jogos e os backups de reversão permanecem

#### Scenario: Ver jogos com a ferramenta
- **WHEN** a ferramenta está instalada em dois jogos e o usuário ativa Ver jogos
- **THEN** o cartão mostra "Em 2 jogos" e um menu lista os dois jogos

#### Scenario: Versões em cache
- **WHEN** o cache tem uma versão em uso, uma versão antiga e uma Nightly
- **THEN** cada versão aparece com seu tamanho e verificação SHA-256, com as marcas Em uso e Nightly

### Requirement: Painel Geral
O tópico Geral SHALL reunir as preferências deste PC: inicialização (iniciar com o Windows, iniciar minimizado, fechar para a bandeja), sessões (resumo pós-jogo), biblioteca (visualização padrão, tamanho das capas, abrir em, barra de status), e idioma e atalhos. O cartão de inicialização SHALL aparecer somente onde o sistema oferece segundo plano e iniciar com o sistema.

#### Scenario: Abrir Geral no Windows
- **WHEN** o usuário abre Geral no Windows
- **THEN** o painel mostra os cartões Inicialização, Sessões, Biblioteca, e Idioma e atalhos com os valores atuais

#### Scenario: Abrir Geral no Linux
- **WHEN** o usuário abre Geral no Linux
- **THEN** o cartão Inicialização não aparece, e os demais cartões aparecem

#### Scenario: Desligar o resumo pós-jogo
- **WHEN** o usuário desliga Resumo pós-jogo
- **THEN** o fim de uma sessão não abre mais o resumo, e a escolha continua após reiniciar

#### Scenario: Ver atalhos
- **WHEN** o usuário ativa Ver atalhos
- **THEN** a lista de atalhos de teclado abre sobre o modal e, ao fechá-la, o foco volta para Ver atalhos

### Requirement: Painel Sobre
O painel Sobre SHALL mostrar a marca, o nome e a versão instalada com a data do build, o sistema e a arquitetura; Atualizações; Diagnóstico com Mostrar log recente, Abrir pasta de logs, Copiar informações do sistema e Relatar um problema; Licenças com a licença GPL-3.0-only, o resumo das licenças de arte, fonte e runtime e os avisos completos em visualização rolável; e links para site, termos e privacidade.

#### Scenario: Ler avisos de licença
- **WHEN** o usuário ativa Mostrar avisos de licença no painel Sobre
- **THEN** os avisos completos abrem num diálogo rolável sobre o modal, e fechá-lo devolve o foco ao painel Sobre

#### Scenario: Copiar informações do sistema
- **WHEN** o usuário ativa Copiar em Informações do sistema
- **THEN** a área de transferência recebe a versão, o build, o sistema e a arquitetura, os plugins e as lojas detectadas, sem tokens, credenciais, nomes de conta ou caminhos do perfil do usuário

#### Scenario: Abrir um link
- **WHEN** o usuário ativa o link do site, dos termos ou da privacidade
- **THEN** a página correspondente abre no navegador do sistema e o modal continua aberto

### Requirement: Atualizações no painel Sobre
O grupo Atualizações SHALL mostrar o estado da atualização, Verificar atualizações, a ação que cabe ao estado, o interruptor "Verificar atualizações automaticamente" e o seletor de canal Estável/Nightly, conforme `desktop-app-updates`. Numa cópia sem chave de atualização, o grupo SHALL só dizer que ela não procura atualizações.

#### Scenario: Cópia sem chave
- **WHEN** o usuário abre Sobre numa cópia feita sem chave de atualização
- **THEN** o grupo diz que esta cópia não procura atualizações e não mostra botão nem interruptor

#### Scenario: Versão nova
- **WHEN** há uma versão nova
- **THEN** o grupo mostra a versão, as novidades e a ação para atualizar, e nada é baixado antes da escolha do usuário

#### Scenario: Trocar de canal
- **WHEN** o usuário escolhe Nightly ou Estável no seletor de canal
- **THEN** a preferência é aplicada e persistida, e o grupo passa a mostrar o estado do novo canal

### Requirement: Relatar um problema no painel Sobre
Preparar relato SHALL abrir um diálogo com o texto exato do relato, conforme `desktop-problem-report`. O aplicativo SHALL NOT enviar o texto. A página de relatos SHALL abrir no navegador só quando o usuário a escolher no diálogo.

#### Scenario: Preparar o relato
- **WHEN** o usuário ativa Preparar relato
- **THEN** o diálogo mostra o texto, com Copiar relato e Abrir a página de relatos, e nenhuma página abre sozinha

### Requirement: Preferências aplicam imediatamente
Interruptores, rádios, seletores e controles segmentados do modal SHALL aplicar e persistir a mudança no momento da interação, sem botão de salvar. A exceção são os controles do cartão Proteção automática do painel Backups, que seguem o requisito de alterações salvas em grupo.

#### Scenario: Trocar o tema da barra de status
- **WHEN** o usuário desliga a barra de status
- **THEN** a escolha é aplicada e persistida imediatamente, sem barra de alterações não salvas

#### Scenario: Falha ao salvar uma preferência
- **WHEN** a gravação de uma preferência alterada falha
- **THEN** o controle volta ao valor salvo e um toast explica que não foi possível salvar

### Requirement: Edições de texto exigem salvar
Os controles do cartão Proteção automática, no painel Backups, SHALL manter a alteração como pendente até o usuário salvar. Cada linha alterada SHALL mostrar um marcador de alteração e, quando for um texto, o valor salvo anterior. Enquanto houver alteração pendente, uma barra fixa na base do painel SHALL mostrar "Alterações não salvas", a quantidade, Reverter e Salvar alterações.

#### Scenario: Descartar edição
- **WHEN** o usuário altera a pasta de destino e desliga o backup automático, e ativa Reverter
- **THEN** os dois controles voltam aos valores salvos, os marcadores somem e a barra de alterações desaparece

#### Scenario: Marcar linhas alteradas
- **WHEN** o usuário altera a pasta de destino
- **THEN** a linha mostra o marcador de alteração e "Antes:" com a pasta salva, e a barra informa "1 configuração alterada"

#### Scenario: Salvar com o teclado
- **WHEN** há alterações pendentes e o usuário pressiona `Ctrl+S`
- **THEN** as alterações são salvas como por Salvar alterações

### Requirement: Confirmação de descarte
Fechar o modal ou trocar de tópico com edições pendentes SHALL abrir um diálogo de alerta sobre o modal. O diálogo pergunta se as alterações devem ser descartadas, lista o nome de cada campo com edição pendente e oferece Continuar editando e Descartar. Continuar editando SHALL manter o modal e a edição. Descartar SHALL desfazer a edição e concluir a ação pedida.

#### Scenario: Fechar com edição pendente
- **WHEN** a pasta de destino tem edição pendente e o usuário pressiona `Esc`
- **THEN** o diálogo de alerta abre com o foco em Continuar editando, lista "Destino dos backups", e o modal continua aberto atrás dele

#### Scenario: Confirmar descarte ao trocar de tópico
- **WHEN** o alerta foi aberto ao selecionar outro tópico e o usuário ativa Descartar
- **THEN** a edição é desfeita e o tópico escolhido é exibido

### Requirement: Feedback por toast
Resultados de ações concluídas em segundo plano SHALL ser anunciados num toast sobre a janela, com ícone de estado, texto curto e ação de dispensar. O toast SHALL aparecer no canto inferior direito, desaparecer sozinho após alguns segundos, não roubar o foco, e ser anunciado por leitores de tela.

#### Scenario: Loja conectada
- **WHEN** a autenticação de uma loja termina e o catálogo é importado
- **THEN** um toast informa a quantidade de jogos importados

#### Scenario: Loja desconectada
- **WHEN** o usuário sai de uma loja
- **THEN** um toast informa que os jogos instalados continuam na biblioteca

#### Scenario: Falha ao salvar preferência
- **WHEN** uma preferência alterada não pôde ser gravada
- **THEN** um toast de erro nomeia o problema e não desaparece até o usuário dispensá-lo

### Requirement: Teclado e foco no modal
O modal SHALL prender o foco enquanto aberto: Tab e Shift+Tab circulam apenas pelos controles do modal ou do diálogo mais interno. `Ctrl+F` com o modal aberto SHALL focar a busca das configurações. Todo controle focado SHALL ter um indicador de foco visível. `Esc` SHALL fechar primeiro o menu aberto ou o diálogo mais interno, depois o modal.

#### Scenario: Focar a busca
- **WHEN** o modal está aberto e o usuário pressiona `Ctrl+F`
- **THEN** o campo de busca das configurações recebe o foco e a busca da biblioteca não é ativada

#### Scenario: Esc com menu aberto
- **WHEN** o usuário abre a lista de atalhos de uma loja e pressiona `Esc`
- **THEN** só a lista fecha e o modal continua aberto

### Requirement: Controles acessíveis
Cada controle do modal SHALL expor a leitores de tela papel, nome e estado. Isso inclui itens de navegação (selecionado), interruptores (ligado/desligado), rádios e segmentados (escolhido), botões e campos (rótulo e erro), e o estado da conta de cada loja. Estado SHALL nunca ser comunicado apenas por cor.

#### Scenario: Interruptor anunciado
- **WHEN** um leitor de tela foca o interruptor "Sync with GameNode"
- **THEN** ele anuncia o rótulo, o papel de interruptor e se está ligado ou desligado

#### Scenario: Cartão de loja anunciado
- **WHEN** um leitor de tela foca o cartão da conta de uma loja
- **THEN** ele anuncia o estado da conexão, a identidade quando houver e as contagens de jogos

### Requirement: Modal se adapta ao tamanho da janela
O modal SHALL abrir com 960×720 px lógicos, ou menor para caber na janela com margem de 16 px em todos os lados, e SHALL poder ser movido pela barra de título e redimensionado pelo canto inferior direito. A barra de título, a navegação lateral e a barra de alterações não salvas SHALL ficar fixas; só o conteúdo do painel rola.

#### Scenario: Janela pequena
- **WHEN** a janela principal é menor que o tamanho padrão do modal
- **THEN** o modal inteiro cabe na janela, a barra de título e a navegação lateral continuam visíveis, e o conteúdo do painel rola

#### Scenario: Mover e redimensionar
- **WHEN** o usuário arrasta a barra de título e o canto inferior direito
- **THEN** o modal muda de posição e de tamanho, sempre dentro da janela

### Requirement: Modal não bloqueia a interface
Operações iniciadas no modal que tocam disco, rede ou processos SHALL rodar fora da thread de interface. Exemplos: salvar preferências, validar destino, reescanear, ler avisos de licença, verificar a sessão de uma loja e sincronizar o catálogo. Enquanto uma operação estiver em andamento, o controle afetado SHALL indicar progresso e evitar reenvio, e o resto do modal SHALL continuar responsivo.

#### Scenario: Validação lenta do destino
- **WHEN** a validação de uma nova pasta de destino demora
- **THEN** Salvar alterações indica progresso e fica indisponível, e o usuário ainda consegue navegar entre tópicos

#### Scenario: Verificação lenta de uma loja
- **WHEN** a verificação da conta de uma loja demora
- **THEN** o cartão indica progresso e o usuário ainda consegue navegar entre tópicos, rolar o painel e fechar o modal

### Requirement: Textos do modal traduzidos
Todos os rótulos, descrições, estados, erros, alertas e toasts do modal SHALL estar disponíveis em inglês e português do Brasil, usando a mesma seleção de idioma do restante do shell. Nomes de lojas, nomes de plugins, nomes de exibição e caminhos SHALL aparecer como recebidos.

#### Scenario: Desktop em português do Brasil
- **WHEN** o aplicativo inicia com locale pt-BR e o usuário abre o modal
- **THEN** a navegação, os títulos dos painéis, os controles e os alertas aparecem em português do Brasil, e nomes de lojas e caminhos não mudam

### Requirement: Sistema visual do modal
O modal SHALL usar os controles, as cores, a tipografia Roboto embutida, os raios, as sombras e os movimentos compartilhados do aplicativo, descritos em `DESIGN.md`. Marcações de design como "NOVO" SHALL NOT aparecer no aplicativo.

#### Scenario: Mesmo visual do restante do aplicativo
- **WHEN** o usuário abre o modal a partir de qualquer página
- **THEN** os controles do modal têm a mesma aparência e o mesmo comportamento dos controles das páginas

#### Scenario: Funcionalidade web ausente
- **WHEN** o modal é inspecionado
- **THEN** não há Premium, edição de perfil, notificações, limite de espaço de backups nem MCP, e nenhuma etiqueta "NOVO"

### Requirement: Mensagem só depois do resultado
Salvar as configurações de backup e sair de uma loja SHALL mostrar a mensagem de sucesso só depois do resultado. Se a gravação for recusada, os valores digitados SHALL continuar pendentes e o motivo SHALL aparecer. Um interruptor que aplica na hora SHALL NOT mostrar mensagem de sucesso.

#### Scenario: Pasta de backup recusada
- **WHEN** o usuário salva uma pasta de destino que o aplicativo recusa
- **THEN** só o erro aparece, e a barra de alterações continua com o valor digitado

#### Scenario: Credencial que não pôde ser apagada
- **WHEN** o usuário sai de uma loja e os dados de acesso não podem ser apagados
- **THEN** uma mensagem de erro diz isso, sem mensagem de sucesso

#### Scenario: Interruptor de sincronização
- **WHEN** o usuário liga a sincronização com o GameNode
- **THEN** o interruptor mostra o novo estado e nenhum toast aparece

### Requirement: A failed preference goes back alone
When saving a preference fails, or the system refuses to apply it, the application SHALL put back only that preference, on the screen and in the saved data, and SHALL keep every other setting changed since. If the user has already chosen another value for it, that value SHALL stay. After a failure, the start entry of Windows SHALL be written again to agree with the saved preference. Correcting a failure SHALL NOT start another correction.

#### Scenario: Windows refuses the start entry
- **WHEN** the user turns "Start with Windows" on, then turns the status bar off, and the start entry cannot be written
- **THEN** "Start with Windows" goes back to off with a message, and the status bar stays off
- **AND** both values are the same after a restart

#### Scenario: Another choice in the meantime
- **WHEN** the change to one language fails after the user chose a second language
- **THEN** the second language stays

#### Scenario: Only the saved data fails
- **WHEN** the start entry was written but the preference could not be saved
- **THEN** the preference goes back and the application writes the start entry again with the old value

### Requirement: Painel RTSS
No Windows, o painel Overlay SHALL mostrar o estado do RTSS com a ação que falta, o perfil padrão com uma prévia, e quantos jogos o usam.

#### Scenario: Editar o perfil padrão
- **WHEN** o usuário muda uma opção do perfil padrão
- **THEN** a mudança vale na hora, sem um botão Salvar, para todos os jogos que usam o perfil padrão; só o limite de FPS espera por "Aplicar"

#### Scenario: Configuração pendente
- **WHEN** o RTSS está instalado e ainda não foi configurado
- **THEN** o painel oferece configurar o RTSS e avisa que o Windows vai pedir permissão de administrador

#### Scenario: RTSS pronto
- **WHEN** o RTSS está configurado e aberto
- **THEN** o painel diz que ele está pronto e oferece "Remover do RTSS"

#### Scenario: Limite de FPS
- **WHEN** o usuário vê o perfil padrão no Windows
- **THEN** o painel oferece o limite de FPS com "Aplicar" e avisa que ele vale também para jogos desativados e outros programas 3D

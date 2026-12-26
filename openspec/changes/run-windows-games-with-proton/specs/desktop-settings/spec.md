# Spec Delta

## MODIFIED Requirements

### Requirement: Tópicos sem suporte nesta plataforma
Os tópicos Jogos DRM-free e Backups SHALL continuar listados em qualquer sistema. No Linux, Jogos DRM-free
SHALL funcionar com jogos manuais e runtimes Windows; Backups de saves SHALL explicar que o recurso existe na
versão para Windows, sem controles de destino ou de espaço. As cópias dos dados do GameNode SHALL aparecer em
Backups em qualquer sistema.

#### Scenario: Jogos DRM-free no Linux
- **WHEN** o usuário abre Jogos DRM-free no Linux
- **THEN** o painel está disponível com Adicionar jogo e os runtimes Windows, sem pastas monitoradas, verificação de pastas, backups ou ferramentas de jogo

#### Scenario: Backups no Linux
- **WHEN** o usuário abre Backups num sistema sem suporte
- **THEN** o painel mostra o cartão Dados do GameNode, a pílula "Indisponível neste sistema" para os saves e nenhum controle de backup de saves

### Requirement: Painel Jogos DRM-free
Com suporte a jogos DRM-free, no Windows o tópico SHALL listar pastas monitoradas, verificação, preferências
de descoberta, descobertas ignoradas e Adicionar a partir do executável. No Linux SHALL oferecer Adicionar jogo
e a seção Runtimes do Windows com ferramentas, Proton do catálogo, download, padrão e remoção.

#### Scenario: Pasta monitorada
- **WHEN** o usuário adiciona uma pasta pelo seletor nativo
- **THEN** a pasta aparece na lista em verificação, instalações reconhecidas são adicionadas automaticamente, descobertas ambíguas aguardam revisão, e a linha mostra a quantidade de jogos ao terminar

#### Scenario: Pasta indisponível
- **WHEN** a unidade de uma pasta monitorada é desconectada
- **THEN** a linha mostra o ícone e o estado Indisponível desde quando, mantém a quantidade de jogos conhecida e não oferece Verificar

#### Scenario: Redefinir descobertas ignoradas
- **WHEN** há 4 descobertas ignoradas e o usuário ativa Redefinir descobertas ignoradas
- **THEN** a contagem passa a zero e as instalações voltam a ser consideradas na próxima verificação

#### Scenario: Runtimes do Windows no Linux
- **WHEN** o usuário abre Jogos DRM-free no Linux
- **THEN** a seção mostra se o UMU e o Python do sistema servem, as versões de Proton instaladas ou disponíveis no catálogo e qual é o padrão

#### Scenario: Baixar ou remover um runtime
- **WHEN** o usuário escolhe Baixar numa versão do catálogo ou Remover numa versão sem jogo em execução
- **THEN** o progresso aparece sem bloquear o modal e o catálogo reflete o resultado; remover uma versão em uso é recusado com explicação

#### Scenario: Ferramentas desatualizadas ou ausentes
- **WHEN** nenhum `umu-run` do sistema e nenhum Python compatível existem
- **THEN** a seção explica o que será baixado e oferece instalar somente após confirmação

### Requirement: Painel Sobre
O painel Sobre SHALL mostrar a marca, o nome e a versão instalada com a data do build, o sistema e a arquitetura; Atualizações; Diagnóstico com Mostrar log recente, Abrir pasta de logs, Copiar informações do sistema e Relatar um problema; Licenças com a licença GPL-3.0-only, o resumo das licenças de arte, fonte e runtime e os avisos completos em visualização rolável; e links para site, termos e privacidade.

#### Scenario: Ler avisos de licença
- **WHEN** o usuário ativa Mostrar avisos de licença no painel Sobre
- **THEN** os avisos completos abrem num diálogo rolável sobre o modal, e fechá-lo devolve o foco ao painel Sobre

#### Scenario: Licenças de runtime gerenciado
- **WHEN** UMU, Python ou um Proton gerenciado está instalado e o usuário abre Licenças em Sobre
- **THEN** os avisos mostram nome, versão, licença e link de origem de cada componente instalado

#### Scenario: Copiar informações do sistema
- **WHEN** o usuário ativa Copiar em Informações do sistema
- **THEN** a área de transferência recebe a versão, o build, o sistema e a arquitetura, os plugins e as lojas detectadas, sem tokens, credenciais, nomes de conta ou caminhos do perfil do usuário

#### Scenario: Abrir um link
- **WHEN** o usuário ativa o link do site, dos termos ou da privacidade
- **THEN** a página correspondente abre no navegador do sistema e o modal continua aberto

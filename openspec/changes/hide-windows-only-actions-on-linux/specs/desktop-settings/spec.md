# Spec Delta

## MODIFIED Requirements

### Requirement: Tópicos sem suporte nesta plataforma
Os tópicos Jogos DRM-free, Backups e Ferramentas SHALL continuar listados em qualquer sistema. Em sistema sem suporte a jogos DRM-free ou a backups de saves, o painel SHALL explicar que o recurso existe na versão para Windows, sem controles de pasta, de destino ou de espaço. As cópias dos dados do GameNode SHALL aparecer em Backups em qualquer sistema.

#### Scenario: Jogos DRM-free no Linux
- **WHEN** o usuário abre Jogos DRM-free num sistema sem suporte
- **THEN** o painel mostra a pílula "Indisponível neste sistema" e nenhum controle de pastas

#### Scenario: Backups no Linux
- **WHEN** o usuário abre Backups num sistema sem suporte
- **THEN** o painel mostra o cartão Dados do GameNode, a pílula "Indisponível neste sistema" para os saves e nenhum controle de backup de saves

## ADDED Requirements

### Requirement: A busca encontra só o que o painel mostra
A busca nas configurações e os itens de Configurações da paleta de comandos SHALL considerar só as linhas que o painel mostra neste sistema e neste momento. Um tópico SHALL continuar encontrável pelo título e pela descrição.

#### Scenario: Início com o Windows no Linux
- **WHEN** o usuário digita "iniciar com o Windows" na busca, no Linux
- **THEN** a navegação mostra "Nenhuma configuração encontrada"

#### Scenario: Título de um tópico sem suporte
- **WHEN** o usuário digita "DRM" na busca, no Linux
- **THEN** a navegação mostra o tópico Jogos DRM-free, que explica que o recurso não está disponível

# Spec Delta

## ADDED Requirements

### Requirement: Painel Proton
No Linux, as configurações SHALL ter o tópico Proton no grupo Biblioteca, depois de Jogos DRM-free. O painel SHALL mostrar a versão padrão, com a opção Automático, as versões encontradas com nome e pasta, e as pastas que o usuário adicionou, com Adicionar pasta e Remover da lista. No Windows, o tópico e suas linhas de busca SHALL ficar ausentes.

#### Scenario: Escolher a versão padrão
- **WHEN** o usuário escolhe GE-Proton11-20 como padrão
- **THEN** a escolha é salva, e os jogos sem versão própria passam a usá-la na próxima vez que abrirem

#### Scenario: Nenhuma versão encontrada
- **WHEN** não há nenhuma versão no computador
- **THEN** o painel mostra Automático e explica que o Proton será baixado na primeira vez que um jogo abrir

#### Scenario: Remover uma pasta da lista
- **WHEN** o usuário remove uma pasta que adicionou
- **THEN** suas versões saem da lista e nenhum arquivo é apagado

#### Scenario: Windows
- **WHEN** o usuário abre as configurações no Windows ou busca "Proton" nelas
- **THEN** o tópico não aparece

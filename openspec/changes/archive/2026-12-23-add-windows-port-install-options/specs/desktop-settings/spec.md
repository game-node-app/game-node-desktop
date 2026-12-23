# Spec Delta

## MODIFIED Requirements

### Requirement: Navegação por tópicos

A navegação lateral do modal SHALL listar os tópicos em três grupos rotulados, nesta ordem: Conta (Conta e sincronização); Biblioteca (Lojas, Jogos DRM-free, Ports, Backups); Aplicativo (Geral, Ferramentas, Plugins, Sobre). O tópico Ports SHALL existir em builds Linux e Windows; macOS não o lista, porque não executa ports. Cada tópico tem ícone e rótulo, e exatamente um aparece selecionado. Selecionar um tópico SHALL trocar o painel à direita, mostrando título e descrição do tópico, e levar a rolagem do painel ao topo. O tópico Plugins SHALL mostrar a quantidade de plugins listados. O rodapé da navegação SHALL mostrar o nome e a versão do aplicativo. O tópico selecionado SHALL ser lembrado enquanto o aplicativo estiver em execução, mas não SHALL ser persistido entre reinícios. Tópicos sem suporte neste sistema (Jogos DRM-free, Backups) SHALL continuar listados e explicar no painel que não estão disponíveis neste sistema.

#### Scenario: Trocar de tópico
- **WHEN** o usuário seleciona Jogos DRM-free, Ports, Plugins, Backups ou Ferramentas (`Tools`) na navegação lateral
- **THEN** o tópico escolhido aparece selecionado, o painel mostra seu título e descrição, e o conteúdo começa no topo

#### Scenario: Grupos da navegação
- **WHEN** o usuário abre as configurações
- **THEN** a navegação mostra os rótulos Conta, Biblioteca e Aplicativo com seus tópicos na ordem definida, e o rodapé mostra "GameNode Desktop" e a versão instalada

#### Scenario: Reabrir na mesma execução
- **WHEN** o usuário fecha o modal com Sobre selecionado e o reabre sem reiniciar o aplicativo
- **THEN** o modal abre em Sobre

#### Scenario: Abrir num tópico específico
- **WHEN** a explicação de sincronização da primeira execução é dispensada com a opção de abrir as configurações
- **THEN** o modal abre no tópico Conta e sincronização, que contém "Sync with GameNode"

#### Scenario: Ports no Windows
- **WHEN** o usuário abre Settings numa build Windows
- **THEN** a navegação mostra o tópico Ports no grupo Biblioteca

#### Scenario: macOS sem Ports
- **WHEN** o usuário abre Settings numa build macOS
- **THEN** a navegação não mostra o tópico Ports e os demais tópicos continuam nos grupos e na ordem definidos

## ADDED Requirements

### Requirement: Ports panel on Windows

No Windows, o painel Ports SHALL mostrar a busca pela cópia com a mesma lista editável do Linux: pastas padrão e adicionadas, habilitar, remover e adicionar em Settings e no diálogo de instalação. O formato de instalação SHALL permanecer apenas no Linux e não aparecer no painel Windows.

#### Scenario: Painel Windows
- **WHEN** o usuário abre Ports numa build Windows
- **THEN** o painel mostra o interruptor e a lista de pastas da busca, e não mostra o controle de formato

#### Scenario: Primeira abertura no Windows
- **WHEN** o usuário abre Ports pela primeira vez no Windows
- **THEN** o interruptor está ligado e a lista mostra a pasta Downloads como *Sugerida* e selecionada

#### Scenario: Editar a lista no diálogo
- **WHEN** o usuário edita a lista no diálogo de instalação no Windows
- **THEN** a alteração é salva e a busca roda de novo, como no Linux

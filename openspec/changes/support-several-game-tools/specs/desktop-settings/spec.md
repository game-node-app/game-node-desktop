# Spec Delta

## MODIFIED Requirements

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

#### Scenario: Várias ferramentas
- **WHEN** o usuário abre Ferramentas
- **THEN** OptiScaler e MFG Unlocker aparecem em linhas próprias, cada uma com seu resumo, licença e número de jogos, e MFG Unlocker tem a marca Experimental

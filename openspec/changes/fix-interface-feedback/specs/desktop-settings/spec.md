# Spec Delta

## ADDED Requirements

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

---
release: major
---

en: A plugin now uses without asking only the shared data kinds directly below its id; deeper kinds must be named in the permission scope. The id `org.gamenode` is reserved, and a store plugin is asked for its games only while it has `library.discovery`.
pt: Um plugin agora usa sem permissão apenas os tipos de dados compartilhados diretamente abaixo do seu id; tipos mais profundos precisam ser nomeados no escopo da permissão. O id `org.gamenode` é reservado, e um plugin de loja só é consultado pelos jogos enquanto tem `library.discovery`.

en: Sign-in now gives back the `app.gamenode:` address when it ends, the tray icon follows a taskbar that starts late, and a preference that fails to save goes back alone without undoing other changes.
pt: O login agora devolve o endereço `app.gamenode:` ao terminar, o ícone da bandeja acompanha uma barra de tarefas que inicia tarde, e uma preferência que falha ao salvar volta sozinha sem desfazer outras mudanças.

en: The interface now shows success only after a result, opens folders and backup locations correctly, keeps the running game and the real palette actions visible, and disables unavailable actions with their reason. Match origins, relative times, notices, shared-game filters and keyboard menus of games and saved views were corrected.
pt: A interface agora mostra sucesso só depois do resultado, abre pastas e locais de backup corretamente, mantém visível o jogo em execução e as ações reais da paleta, e desabilita ações indisponíveis com o motivo. Origens de correspondência, tempos relativos, avisos, filtros de jogos compartilhados e menus por teclado de jogos e visões salvas foram corrigidos.

en: Tool cache packages are marked verified only when their digest matches the release. Failed plugin updates leave the plugin usable, stopped extensions receive no events, and versions are ordered correctly.
pt: Pacotes em cache de ferramentas só são marcados como verificados quando o resumo corresponde ao da versão. Atualizações de plugin que falham deixam o plugin utilizável, extensões paradas não recebem eventos e as versões são ordenadas corretamente.

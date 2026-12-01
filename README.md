# SensePanel — development kit

Pacote de especificação executável por agente de código. **Não é o aplicativo implementado**. O nome SensePanel é provisório; não implica vínculo com Sony ou PlayStation. A aplicação será um gerenciador desktop Linux para DualSense e DualSense Edge, com Qt 6, C++20, QML e dualsensectl externo.

## Início rápido

1. Extraia o arquivo em uma pasta vazia. Abra a pasta raiz no Codex, preferencialmente no próprio Pop!_OS com COSMIC.
2. Envie o conteúdo de `PROMPT.md` ao agente. Ele deve ler `AGENTS.md` e seguir `docs/IMPLEMENTATION_PLAN.md` em ordem, sem parar a cada fase para pedir aprovação de detalhes ordinários.
3. Autorize somente os acessos necessários (rede para dependências quando preciso, execução de testes locais). Instalações globais, operações Git remotas e alterações de udev exigem autorização separada. Não habilite execução irrestrita como root.
4. Depois da implementação, siga o README atualizado e valide o hardware real conforme `docs/TESTING.md`.

## Ordem de leitura

| Arquivo | Conteúdo |
|---|---|
| `AGENTS.md` | Regras de desenvolvimento e qualidade |
| `PROMPT.md` | Prompt inicial para execução integral |
| `docs/PRODUCT.md` | Escopo, requisitos e critérios de aceite |
| `docs/DESIGN_SYSTEM.md` | Direção artística, tokens e componentes |
| `docs/SCREENS.md` | Fluxos, layout e estados de todas as telas |
| `docs/ARCHITECTURE.md` | Arquitetura e contratos internos |
| `docs/DUALSENSECTL.md` | Referência técnica completa, validações e limitações |
| `docs/LINUX_INTEGRATION.md` | BlueZ, evdev/SDL, tray, Wayland, empacotamento |
| `docs/SECURITY.md` | Modelo de ameaças e segurança |
| `docs/TESTING.md` | Estratégia e testes obrigatórios |
| `docs/IMPLEMENTATION_PLAN.md` | Plano sequencial e gates |
| `docs/DELIVERY.md` | Empacotamento, CI, documentação, definição de pronto |
| `docs/SOURCES.md` | Fontes e versão de referência |
| `contracts/cli-contract.json` | Catálogo estruturado dos comandos |
| `fixtures/cli-fixtures.json` | Exemplos sintéticos de saída para testes |
| `.agents/skills/` | Três skills reutilizáveis para o agente |
| `STATUS.md` | Registro de execução a ser mantido pelo agente |

## Decisões iniciais

- Desktop Linux x86_64, prioridade Pop!_OS/COSMIC e Wayland; suporte X11 secundário.
- Qt 6.4+ (validar versão disponível antes de usar API), C++20, CMake, Qt Quick Controls; nada de Electron ou webview.
- Idioma inicial pt-BR, traduções en-US completas; identificadores técnicos em inglês.
- Aplicativo offline, sem conta, sem telemetria, sem dependência de IA em runtime.
- Ferramenta CLI instalada separadamente; não incorporar código ou binário de terceiros sem revisão de licença.
- Firmware update e execução arbitrária de shell ficam fora da interface de produção, embora documentados.
- Todos os demais comandos públicos seguros, perfis, bandeja, diagnóstico, testador e reconexão assistida fazem parte da entrega integral.

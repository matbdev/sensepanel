# Product requirements

## Objetivo e público
Aplicação desktop para jogadores Linux que desejam administrar DualSense sem abrir Steam, especialmente usuários de COSMIC. A experiência deve ser rápida, local, previsível e agradável. Não é driver, emulador, remapper nem substituto da Steam Input. Não há integração de IA em runtime.

## Escopo obrigatório da versão 1.0

| ID | Requisito | Critério de aceite |
|---|---|---|
| P01 | Detecção USB/BT e múltiplos controles | Seleção estável por serial e transporte, atualização sem reiniciar; distingue ausente, inacessível e conectado |
| P02 | Dashboard | Bateria estimada, estado de carga, transporte, última leitura, firmware, modelo quando verificável; nunca inventa dado |
| P03 | Iluminação | On/off, RGB, brilho, presets locais, padrões dos 5 LEDs auxiliares, modo instantâneo e brilho auxiliar; valida limites |
| P04 | Gatilhos | Todos os efeitos tipados, alvo L2/R2/ambos, editor por 10 zonas, gráficos esquemáticos, opção desligar cada lado e reset de ambos |
| P05 | Áudio | Mic on/off, LED, modo e volume; saída de áudio e volume, incluindo monoheadphone quando versão suportada; aviso USB/BT |
| P06 | Hápticos | Atenuação rumble/gatilho, teste curto de motores só se backend SDL suportar e usuário acionar; botão interromper |
| P07 | Perfis | Criar, duplicar, editar, renomear, excluir, importar/exportar JSON versionado e aplicar; estado parcial se falhar |
| P08 | Automação local | Associação explícita perfil/dispositivo e aplicação opt-in na conexão; não repetir em cada polling; nunca autoaplicar comandos expert |
| P09 | Bandeja | Bateria atualizada, menu abrir/atualizar/desligar BT/sair; degradar graciosamente se COSMIC não expuser tray |
| P10 | Diagnóstico | Verificação CLI e versão, permissões, BlueZ, transporte, logs locais exportáveis com identificação redigida; sem solicitar sudo no app |
| P11 | Input tester | Botões, analógicos, gatilhos, touchpad/gyro apenas quando expostos pelo backend; atualização ao vivo sem gravar inputs; calibrador visual de deadzone sem alterar o sistema |
| P12 | Preferências | Tema escuro/claro/sistema, idioma pt-BR/en-US, intervalo bateria, notificações, minimizar para bandeja opcional, inicialização automática opt-in |
| P13 | Bluetooth | Estado pareado/conectado quando BlueZ disponível, conexão/desconexão explícitas; pareamento via configurações do sistema com instruções |
| P14 | Demo | Dados sintéticos de vários dispositivos, desconexão e erro simuláveis, selo DEMO permanente; sem tocar hardware |
| P15 | Distribuição | Build reproduzível, CTest, desktop entry e ícone original, pacote .deb local e tarball de release; dependências documentadas |
| P16 | Acessibilidade | Navegação por teclado, foco, nomes acessíveis, zoom/escala do sistema, contraste, movimento reduzido, strings traduzíveis |
| P17 | Raw trigger | Painel expert opt-in com bytes validados e confirmação explícita; nunca aplicado automaticamente nem em presets padrão |

## Fora do escopo (decisão de segurança)
- Flash de firmware pela UI, execução arbitrária de shell, pareamento automático que remova dispositivos, criação automática de regras udev, execução privilegiada.
- Remapeamento de botões, emulação Xbox, macros, entrada injetada, overlay de jogos, gravação de áudio, captura global de teclado, integração cloud, contas, telemetria.
- Gatilhos/mic/áudio e outros recursos não verificáveis no modelo/transporte em questão devem aparecer como indisponíveis ou não verificados; não afirmar suporte universal.

## Fluxos principais
- Primeira abertura: detectar CLI → verificar permissões → descobrir dispositivo → dashboard. Sem CLI, apresentar diagnóstico e instruções, além do modo demo. Não instalar nada automaticamente.
- Selecionar dispositivo: trocar contexto, cancelar/descartar resultados obsoletos, carregar dados observados e perfil desejado separadamente.
- Editar: ajustes de baixo risco podem ter prévia ao vivo explicitamente habilitada; padrão aplicar manualmente. Gatilhos, raw e perfis sempre confirmação/aplicação explícita; botão desligar efeitos disponível.
- Desconectar: cancelar comandos pendentes e polling, preservar configurações desejadas, não redirecionar writes a outro dispositivo. Ao reconectar, só reapply se opt-in.
- Sem hardware: modo demo independente; UI real nunca usa valores demo como fallback.

## Requisitos não funcionais
- Janela responsiva a partir de 850×580 lógicos, inicial 1180×780; respeitar escala do compositor e rolagem sem conteúdo cortado. Sem barra de título custom obrigatória.
- UI não bloqueia durante CLI/BlueZ; polling a cada 5 s por padrão, backoff na falha, sem busy loop.
- Sem rede por padrão; sem privilégios de administrador em runtime. Armazenamento local em diretórios XDG.
- Dados de bateria sempre marcados estimados. Não mostrar horas restantes sem medição confiável.
- Perfis não representam necessariamente o estado atual do hardware; mostrar "Desejado", "Enviado (não verificado)" ou "Falhou".
- Objetivos mensuráveis em ambiente de teste: janela interativa durante timeout de 4 s; sem processos órfãos no shutdown; polling limitado; sem crash em 100 ciclos simulados de conexão/desconexão. Não declarar métricas sem medir.

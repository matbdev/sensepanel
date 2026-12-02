# SensePanel — guia detalhado

Ajuste a iluminação, os gatilhos, o microfone e a vibração do seu DualSense no Linux. Acompanhe a bateria de cada controle e receba um aviso quando for hora de desconectar o cabo.

**[Baixar SensePanel para Pop!_OS ou Ubuntu 24.04 (AMD64)](https://github.com/matbdev/sensepanel/releases/latest)**

![Visão geral do SensePanel com um DualSense simulado, a estimativa de bateria e as ações do controle](images/overview.png)

## Primeira conexão

1. Baixe o arquivo `.deb` da release. Na pasta do download, instale com `sudo apt install ./sensepanel_1.1.1_amd64.deb` (ajuste o nome para a versão baixada).
2. Para usar um controle físico, instale o [dualsensectl](#dualsensectl) e conecte o controle por cabo USB de dados ou Bluetooth. Para explorar sem controle, abra o SensePanel e escolha **Ativar Modo Demonstração**.
3. Clique em **Atualizar**, selecione seu controle na barra superior e abra **Escolher cor da luz**. A mudança de cor é enviada quando você edita. Se faltar acesso ao controle, abra **Diagnóstico** na própria tela.

## Recursos

- **Visão geral e seleção multi-controle**: descoberta USB e Bluetooth via `dualsensectl -l`, identificação estável por serial + transporte, bloqueio automático de escritas quando o mesmo serial aparece simultaneamente em USB e Bluetooth (ambiguidade) ou quando o serial é `???`, telemetria de bateria estimada (com timestamp e indicação de leitura desatualizada), firmware (`info`) e desligamento Bluetooth com confirmação explícita.
- **Iluminação**: ligar/desligar barra de luz, cor RGB + código `#RRGGBB`, brilho escalonado (0–255), amostras locais, 5 LEDs auxiliares de jogador (padrões 0–7 com prévia das 5 posições físicas e opção `instant`), nível numérico de brilho auxiliar (0–2), envio automático após edições explícitas.
- **Gatilhos adaptativos (L2 / R2)**: todos os modos tipados (`off`, `feedback`, `weapon`, `bow`, `galloping`, `machine`, `vibration`, `feedback-raw`, `vibration-raw`), validação imediata de desigualdades entre campos (`stop > start`, `second > first`), gráfico esquemático de 10 zonas, editor numérico por 10 zonas, atalhos para desativar cada lado/ambos e painel **Expert Raw** recolhido com aviso e confirmação por operação (nunca salvo em perfis nem autoaplicado).
- **Áudio e Hápticos**: controles HID de microfone (`on/off`, `microphone-led`, `microphone-mode`, `microphone-volume`), roteamento de saída (`internal`, `headphone`, `monoheadphone` quando verificado em `0.7.0`, `both`), volume combinado, atenuação em par (`attenuation RUMBLE TRIGGER`, 0–7) e teste curto de baixa amplitude via SDL2 (<= 600 ms) com botão imediato de interrupção.
- **Teste de entrada (SDL2)**: visualização ao vivo de botões, analógicos (com anel visual de deadzone 0–30% apenas de exibição), gatilhos L2/R2, touchpad e giroscópio opt-in quando expostos pelo backend. Só captura enquanto a página está aberta e nunca registra logs de entrada.
- **Perfis JSON e automação local**: perfis esparsos versionados (`schemaVersion: 1`, limite 256 KiB, validação estrita), presets locais opt-in (*Azul*, *Branco*, *Noturno*, *Sem efeitos*), diff ordenado de aplicação, cancelamento de etapas restantes, relatório de aplicação parcial sem falso rollback, associação local por serial e autoaplicação opt-in (no máximo uma vez por época de conexão; nunca inclui comandos expert nem altera microfone sem consentimento explícito).
- **Integração Linux e Diagnóstico**: BlueZ assíncrono via D-Bus de sistema (conectar/desconectar apenas dispositivos DualSense já pareados; instruções de pareamento no COSMIC), monitor de hotplug `libudev`, bandeja `QSystemTrayIcon` com degradação graciosa se indisponível na sessão COSMIC, inicialização automática XDG opt-in, diagnóstico com redação automática de MAC/serial/`$HOME`.
- **Modo Demonstração isolado**: executável sem hardware com dados sintéticos, seletor de cenários (desconectado, permissão negada, serial duplicado, erro exit-0/stderr, versão desconhecida), selo **DEMO** permanente e armazenamento isolado; nunca chama a CLI real nem toca hardware.

### Alertas de bateria

Em **Preferências → Bateria**, ative os avisos que deseja receber. O alerta de bateria baixa começa em 25% e o de carga em 85%. Ambos vêm desligados. Cada controle usa a estimativa informada pelo `dualsensectl`. Se a leitura pular de 75% para 95% durante a carga, o aviso de 85% chega na leitura de 95%. O SensePanel deve estar aberto ou rodando na bandeja. Com um alerta ativo, ele monitora todos os controles identificáveis.

O aviso de carga dispara uma vez por ciclo. A reconexão e a reinicialização do app preservam esse estado. Para iniciar outro ciclo, o app precisa observar o controle descarregando abaixo do limite. O modo demonstração não envia avisos ao desktop.

### Fora de escopo (decisão de segurança)
- Sem atualização/flash de firmware (`update`), sem `monitor` com comandos de shell, sem execução privilegiada (`sudo`/`pkexec`), sem alteração automática de regras `udev`, sem gravação de áudio, sem captura global de teclado/entrada, sem conta, sem telemetria e sem acesso de rede em runtime.

## Dependências

### dualsensectl
O SensePanel **não incorpora nem instala automaticamente** o `dualsensectl` (licença GPL-2.0). Ele procura o executável em `/usr/bin/dualsensectl` ou `/usr/local/bin/dualsensectl` (ou em caminho absoluto validado manualmente em *Diagnóstico*).

Caso sua distribuição não possua pacote pronto, compile manualmente a partir de um commit revisado de `nowrep/dualsensectl` (referência verificada: `0.7.0`):

```bash
# Dependências de build do dualsensectl (Ubuntu/Pop!_OS 24.04)
sudo apt install meson ninja-build pkg-config libhidapi-dev libudev-dev

git clone https://github.com/nowrep/dualsensectl.git
cd dualsensectl
# Inspecione a tag/commit desejado antes de compilar
meson setup build
ninja -C build
# Instalação opcional em /usr/local/bin (exige permissão explícita):
sudo ninja -C build install
```

### 2. Dependências de compilação e execução (Pop!_OS 24.04 / Ubuntu 24.04)
Verificadas no `apt-cache` (Qt `6.4.2`, SDL `2.30.0`, CMake `3.28.3`):

```bash
sudo apt update && sudo apt install -y \
  build-essential cmake ninja-build pkg-config desktop-file-utils \
  qt6-base-dev qt6-declarative-dev qt6-svg-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools \
  qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts \
  qml6-module-qtquick-templates qml6-module-qtquick-window qml6-module-qtqml \
  qml6-module-qtqml-models qml6-module-qtqml-workerscript qml6-module-qtquick-dialogs \
  qml6-module-qtquick-shapes qml6-module-qttest \
  libsdl2-dev libudev-dev
```
*(Em `fish`, os mesmos comandos podem ser colados em uma única linha ou via `bash -c '...'`.)*

## Atualizações

**Instalação por pacote.** Baixe o novo `.deb` na [última release](https://github.com/matbdev/sensepanel/releases/latest), feche a instância anterior (inclusive na bandeja) e instale com `sudo apt install ./nome-do-pacote.deb`. Os perfis e preferências permanecem no diretório do usuário. Para conferir os downloads, salve o pacote e `SHA256SUMS` na mesma pasta e execute `sha256sum --ignore-missing -c SHA256SUMS`.

**Instalação pelo código-fonte.** Instale as dependências de compilação acima e o GitHub CLI (`gh`). Para repositórios privados, autentique-se antes com `gh auth login`. Use um clone com acesso de leitura ao remoto `origin`:

```bash
git clone https://github.com/matbdev/sensepanel.git
cd sensepanel
./scripts/install.sh --update
```

O script consulta a release estável, busca a tag exata, compila, roda os testes e instala em `~/.local`. Nas próximas atualizações, repita apenas o último comando. Para abrir o aplicativo use o menu do sistema ou `~/.local/bin/sensepanel`.

| Comando dentro do clone | Versão instalada |
|---|---|
| `./scripts/install.sh --update` | Última release estável publicada |
| `./scripts/install.sh --main` | Estado atual da branch de desenvolvimento `main` |
| `./scripts/install.sh` | Cópia local, incluindo suas próprias edições |

## Compilação, execução e testes

### Build Debug e Release (CMake Presets)
```bash
# Debug
cmake --preset debug
cmake --build --preset debug

# Release
cmake --preset release
cmake --build --preset release
```

### Executar o aplicativo
```bash
# Modo real (padrão)
./build/release/sensepanel

# Modo demonstração isolado (sem hardware)
./build/release/sensepanel --demo
```

### Executar a suíte de testes automatizados (sem hardware)
Os testes usam `fake_dualsensectl`, `FakeProcessRunner`, `FakeBlueZClient`, `FakeInputProvider` e `QT_QPA_PLATFORM=offscreen` (sem acessar hardware físico nem alterar arquivos pessoais):

```bash
ctest --preset debug --output-on-failure
# ou na build Release:
ctest --preset release --output-on-failure
```

Para executar com AddressSanitizer / UndefinedBehaviorSanitizer:
```bash
cmake --preset asan
cmake --build --preset asan
ctest --preset asan --output-on-failure
```

## Empacotamento local (`.deb` e `.tar.gz`, sem root)

```bash
# Instalação local em staging (não toca /usr do sistema)
cmake --install build/release --prefix staging/usr

# Geração de pacotes em dist/ (.deb e .tar.gz)
cpack --config build/release/CPackConfig.cmake

# Conferência de integridade
sha256sum dist/sensepanel*
```

Para instalar o `.deb` localmente em ambiente aprovado ou descartável:
```bash
sudo apt install ./dist/sensepanel_1.1.1_amd64.deb
# Desinstalação:
sudo apt remove sensepanel
```

## Permissões HID (`udev`) — referência manual segura

Utilize primeiro as regras padrão já presentes no Pop!_OS (`70-uaccess.rules`, `71-sony-controllers.rules`, `60-steam-input.rules`). Somente se o *Diagnóstico* indicar erro `Permission denied` ao ler o controle, crie um arquivo dedicado com menor privilégio (`TAG+="uaccess"`, sem `chmod 666`, sem grupo amplo `input`):

```udev
# /etc/udev/rules.d/72-sensepanel-dualsense.rules
KERNEL=="hidraw*", ATTRS{idVendor}=="054c", ATTRS{idProduct}=="0ce6", MODE="0660", TAG+="uaccess"
KERNEL=="hidraw*", ATTRS{idVendor}=="054c", ATTRS{idProduct}=="0df2", MODE="0660", TAG+="uaccess"
KERNEL=="hidraw*", KERNELS=="*054C:0CE6*", MODE="0660", TAG+="uaccess"
KERNEL=="hidraw*", KERNELS=="*054C:0DF2*", MODE="0660", TAG+="uaccess"
```

Após criar o arquivo manualmente, recarregue as regras e reconecte o controle:
```bash
sudo udevadm control --reload-rules && sudo udevadm trigger
```
Para desfazer, basta remover `/etc/udev/rules.d/72-sensepanel-dualsense.rules` e recarregar as regras.

## Checklist de validação física manual (T13 — executar com hardware real)

Antes de considerar suporte completo em hardware real, registre versão do Pop!_OS, COSMIC, Qt, `dualsensectl`, modelo/firmware, transporte e se o Steam está aberto/fechado, validando manualmente cada item:

1. **Conexão USB e Bluetooth**: listar dispositivo, conferir bateria/estado de carga (só marcar carregando quando realmente carregando), `info`, desconexão a quente e reconexão. Se houver 2 controles ou USB+BT simultâneos, validar bloqueio por ambiguidade.
2. **Iluminação**: testar `lightbar on/off`, RGB/brilho em intensidade baixa, padrões `player-leds` 0–7 (e direção física dos 5 LEDs) e `led-brightness` 0–2.
3. **Gatilhos**: testar força baixa por lado (`feedback`, `weapon`, `bow`, `galloping`, `machine`, `vibration`, `feedback-raw`, `vibration-raw`), desativando entre testes. Interromper imediatamente em caso de ruído/resistência anormal.
4. **Áudio e Hápticos**: verificar microfone, LED de microfone, rotas de saída em USB e Bluetooth, `attenuation` e teste curto SDL2 (<= 600 ms) com interrupção.
5. **Input Tester**: validar botões, analógicos, L2/R2, touchpad e giroscópio opt-in; sair da página e confirmar que a sessão foi encerrada.
6. **Perfis, Bandeja e Notificações**: criar/exportar/importar/aplicar perfil, testar autoaplicação opt-in uma única vez ao reconectar, desativar autoaplicação, verificar disponibilidade de tray no COSMIC e encerramento normal quando indisponível.
7. **Acessibilidade e Visual**: conferir claro/escuro, 1180×780 e 850×580, navegação por teclado, alto contraste, movimento reduzido e troca `pt-BR`/`en-US`.

## Limitações conhecidas
- **Sem readback de hardware**: `dualsensectl` não oferece leitura das cores, efeitos de gatilho ou roteamento atuais; escritas bem-sucedidas são exibidas como **Enviado (não verificado)**.
- **Flags compartilhadas de áudio**: `microphone-mode` e `speaker` compartilham bits no relatório HID do DualSense e podem sobrescrever uma à outra.
- **Steam e jogos**: o Steam Input ou jogos ativos podem sobrescrever configurações do controle após o envio pelo SensePanel.
- **Bandeja no COSMIC**: a exposição de `StatusNotifierItem` depende dos applets ativos no painel COSMIC; se indisponível, o SensePanel mantém a janela acessível e desabilita *Minimizar para a bandeja*.

## Licença

O código original do SensePanel usa a [licença MIT](../LICENSE). Os créditos e as licenças das dependências estão nos [avisos de terceiros](../assets/)THIRD_PARTY_NOTICES.md). SensePanel é um projeto independente, sem afiliação com a Sony.

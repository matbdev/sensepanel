<div align="center">

<img src="docs/images/sensepanel-hero.svg" alt="SensePanel — Your controller. Your way." width="100%">

<a href="https://www.kernel.org/"><img src="docs/images/badges/linux.svg" alt="Linux" height="30"></a>&nbsp;
<a href="https://www.qt.io/"><img src="docs/images/badges/qt.svg" alt="Qt 6" height="30"></a>&nbsp;
<a href="LICENSE"><img src="docs/images/badges/mit.svg" alt="MIT License" height="30"></a>&nbsp;
<a href="https://github.com/matbdev/sensepanel/actions/workflows/ci.yml"><img src="docs/images/badges/ci.svg" alt="CI and tests — view workflow status" height="30"></a>

[**Download / Versões**](https://github.com/matbdev/sensepanel/releases/latest) · [Issues](https://github.com/matbdev/sensepanel/issues) · [Roadmap](ROADMAP.md) · [English](README.md) · **Português (Brasil)**

</div>

# SensePanel

Personalize seu DualSense no Linux. Ajuste iluminação, gatilhos adaptativos, áudio e vibração em um aplicativo desktop nativo com Qt 6, acompanhe a bateria e salve suas configurações favoritas em perfis.

![Visão geral do SensePanel em modo demonstração](docs/images/overview.png)

## Destaques

| Recurso | O que você pode fazer |
| --- | --- |
| Iluminação | Escolher cores RGB, ajustar brilho e LEDs de jogador em tempo real. |
| Gatilhos adaptativos | Personalizar L2 e R2 independentemente, com efeitos validados e editor de zonas. |
| Bateria | Monitorar controles e receber alertas configuráveis de bateria baixa e limite de carga. |
| Áudio e hápticos | Ajustar microfone, saída de áudio, volume e vibração. |
| Teste de entrada | Visualizar botões, analógicos, gatilhos e sensores disponíveis. |
| Personalização | Escolher aparências do controle, temas claro/escuro e perfis reutilizáveis. |

USB e Bluetooth · Configurações locais · Sem conta ou telemetria em execução · Modo demonstração isolado.

## Primeiros passos

### Pop!_OS / Ubuntu 24.04 (AMD64)

Baixe o DEB e, opcionalmente, o SHA256SUMS na [última release](https://github.com/matbdev/sensepanel/releases/latest). Instale o pacote (ajuste o nome para a versão baixada):

```bash
sudo apt install ./sensepanel_1.1.1_amd64.deb
```

Abra o SensePanel pelo menu de aplicativos. Instale o [dualsensectl](https://github.com/nowrep/dualsensectl) separadamente para usar um controle físico. Conecte por USB ou pareie por Bluetooth nas configurações do sistema. Para explorar sem hardware, use o Modo Demonstração ou `sensepanel --demo`.

### Arch Linux (compatibilidade preliminar)

Compile nativamente a partir do código-fonte, sem utilizar o DEB ou o tarball do Ubuntu.

```bash
sudo pacman -Syu --needed base-devel git cmake ninja qt6-base qt6-declarative qt6-svg qt6-tools sdl2-compat systemd-libs desktop-file-utils
git clone https://github.com/matbdev/sensepanel.git
cd sensepanel
./scripts/install.sh
```

Consulte o [guia de instalação](docs/INSTALLATION.md) e o [guia detalhado em português](docs/USER_GUIDE.pt-BR.md). Ainda é necessário documentar a validação física e do ambiente gráfico no Arch.

## Compatibilidade

| Plataforma | Situação |
| --- | --- |
| Ubuntu 24.04 (x86_64) | Compilação, testes e teste do pacote automatizados |
| Pop!_OS / COSMIC | Desktop alvo e distribuição DEB |
| Arch Linux (x86_64) | Instruções preliminares de compilação; validação pendente |
| Outras distribuições | Possível compilação local; não verificadas |

DualSense e DualSense Edge são modelos alvo. Os recursos dependem do transporte, firmware, permissões e versão da CLI (referência verificada 0.7.0). O sucesso de um envio não confirma o estado físico. Os percentuais de bateria são estimativas; o alerta de carga não interrompe fisicamente o carregamento.

## Documentação

- [Instalação e atualizações](docs/INSTALLATION.md)
- [Guia detalhado em português](docs/USER_GUIDE.pt-BR.md)
- [Arquitetura](docs/ARCHITECTURE.md) · [Testes](docs/TESTING.md) · [Segurança](docs/SECURITY.md)
- [Contribuição](CONTRIBUTING.md) · [Changelog](CHANGELOG.md) · [Roadmap](ROADMAP.md)
- [Apresentação e materiais visuais](docs/PRESENTATION.md)

## Licença

[MIT](LICENSE). Consulte os [avisos de terceiros](assets/THIRD_PARTY_NOTICES.md). O SensePanel é independente e não possui afiliação com a Sony.

# Status do Projeto — Xbox 360 Generic USB Bluetooth (`xbox-blutooth`)

> Documento de handoff para continuidade em **PC x86 (Linux/WSL)** e posterior validação no **Xbox 360 E (ABadAvatar + XeUnshackle + Aurora)**.

## Atualização de 11/12/2026 (v0.1.2)

- Primeiro teste de campo em **RGH** (não ABadAvatar): o console sobe sem pendrive, e o desenho assumia `Mass0` sempre presente. O log do cliente mostrou Mass0 em `DEVICE_REMOVED`, IPC 100% falho e `stored=0` (ele nunca conseguiu parear). Correção: mailbox (request/reply/scan), `bt_devices.ini` e firmware tentam o Mass0 primeiro e caem para `Harddisk0\Partition1`; com pendrive o comportamento é o mesmo de antes.
- `bt_trace`: a abertura dos caminhos era de uma vez só — no RGH o plugin carrega antes de o HD montar e a cópia do HD nunca era tentada de novo. Agora há retry de 1 s por caminho, volume que some volta à fila de abertura e o `bt360_diag.log` também é gravado no HD.
- Modo `bt360_noreset.txt`: registra o driver sem resetar o barramento (preserva o Wi-Fi interno do 360 S/E); em troca o adaptador precisa ser espetado depois que a dashboard abre.
- **Em investigação:** congelamento com luz vermelha no RGH (ao ir para standby após download em idle e ao abrir um jogo). O log termina sem erro em nível de kernel; próximo passo é o teste de isolamento com `bt360_noreset.txt` e o `launch.ini` do cliente. Esta versão **não** afirma corrigir o congelamento.
- `xbox/bt360_proto.xex` da release v0.1.2: 188416 bytes, 38909 instruções, sem FPU/VMX.

## Atualização de 02/12/2026

- O painel do Xbox (guia) abria pelo botão PS do controle pareado mas só o controle
  original navegava nele. Causa: o plugin pedia o painel sempre para o usuário 0
  (`XamInputSendXenonButtonPress(0)`), e o painel só lê o controle do usuário que o
  abriu; a "soma" do pareado na leitura do usuário 0 dependia de um latch que o
  botão Xbox do controle original invertia. Como no bt360 (Tupapa2712), o pareado
  agora abre o painel no user index que o `XamUserBindDeviceCallback` lhe deu, e as
  teclas (`GetKeystroke` 403/409) são entregues ao usuário do próprio pareado, com um
  rastreador por usuário. A soma no usuário 0 ficou só para `dash.xex`.
- O log do console mostrou que o painel aberto pelo pareado pede tecla pelo
  `XamInputGetKeystrokeHud` (409) com o usuário 1, e que esse ordinal recebe a tecla
  no segundo argumento: `(user, key)`, com r4 na pilha do hud e r5 nulo. O gancho
  antigo lia a tecla no terceiro argumento, como no 403, e nunca injetou nada.
  O 409 agora usa a assinatura certa; o 413 (HudEx) não é chamado e não é desviado.
- Com a tecla certa, o painel ainda não navegava: enquanto o painel ficava aberto, a
  thread do plugin passava de 16 a 32 s sem rodar (núcleo de hardware 2, prioridade
  padrão do xsdk). O HID do pareado congelava, o direcional se perdia e o B saía com
  atraso. Como no bt360, a thread agora roda no núcleo 4 com prioridade +2 (linha
  `thread:` no log) e o toque do guia sai do gancho `XInputdReadState`, na thread de
  entrada do XAM, com reserva pela thread do plugin após 300 ms.
- Confirmado no console em 03/12/2026: o controle pareado abre o painel e navega nele.
- `xbox/bt360_proto.xex` da release v0.1.1: 184320 bytes, 38319 instruções, sem
  FPU/VMX, imagem até `0x9147E868` (limite `0x9147F000`).

## Atualização de 26/11/2026

O repositório em `main` está em `7784beb` (tarefas `#000058` a `#000070`), publicado em
https://github.com/JoaoCarlosPereira/xbox360-bluetooth. O `bt360_proto.xex` desse
commit tem 131072 bytes e 26931 instruções, sem ponto flutuante nem VMX, e já
foi copiado para `Usb:\Apps\BTManager`. Ele só entra na memória no próximo boot.

O que o console já mostrou antes desse xex:

- O UGREEN sobe com o plugin e o adaptador chega em "pronto".
- Os dois DualShock gravados (`20:29:92:82:2F:67` e `20:29:92:81:82:73`)
  reconectam. Depois de timeout de página ou de conexão o rádio escuta por
  20 s, aceita o endereço gravado e, no segundo link que entra, pede cifra.
- Cada DualShock recebe o jogador do usuário que o XAM entrega. Com o controle
  original no usuário 0, ele continua no jogador 1 e os DualShock vão para os
  jogadores seguintes.
- A leitura do jogador 1 guarda os botões do original e soma os dos DualShock.
  A troca que substituía o original foi removida.
- Aurora, jogos e o BTManager enxergam o estado do controle. A tela nativa de
  perfil ("Entrar") não: ela pede tecla, não o estado. Com o DualShock marcado
  como jogador 1 ela continuava muda, e o original também não saía da tela
  quando a leitura dele tinha sido desviada.

O xex que está no HD, ainda sem boot confirmado, copia o corpo inteiro de
`XamInputGetKeystroke` (ordinal 403, cerca de dez instruções) para não derrubar
o teclado, e devolve A e direcional do DualShock quando o original não tem
tecla. O `GetKeystrokeHud` (409) só é desviado se o prólogo for seguro.

Ainda aberto: confirmar nesse boot a tela de perfil com os dois controles,
o canal HID do segundo DualShock (a remontagem ACL deixou de misturar os
handles) e o critério de pronto da entrega. Não há quatro controles ao mesmo
tempo: o rádio mantém dois links.

## Atualização de 24/11/2026

- `make test` usa respostas HCI simuladas e não depende de `hci0`; os perfis
  listados são simulações, não evidência de compatibilidade com cada dongle.
- `make test-live HCI_INDEX=3` seleciona um controlador HCI e requer acesso HCI
  bruto; sem índice, usa `hci0`. Em 24/11/2026 o UGREEN foi identificado como
  `hci3` e respondeu aos comandos de leitura de versão e endereço. O Reset é
  simulado e os demais perfis são descritores simulados sobre o mesmo adaptador.
- O teste de firmware inclui um EPATCH sintético; uma imagem externa pode ser
  escolhida com `RTL_FIRMWARE`. A imagem local foi testada após descompressão:
  30.210 bytes de patch e configuração e 120 fragmentos.
- As referências foram recuperadas em `research/repos/`. O toolchain GCC 15.3
  e as bibliotecas do xsdk foram compilados localmente; o plugin e a UI geraram
  `build/plugin/bt360_proto.xex` e `build/ui/BTManager.xex`.
- O build `BTMANAGER_XENIA=ON` usa `VdSwap` para contornar a inicialização
  do controlador de vídeo que o Xenia não emula. A renderização em 720p e a
  navegação até o slot P2 foram verificadas no Xenia Canary Linux.
- O BTManager tem um painel gráfico em português, com abas de controles,
  dispositivos pareados e busca. O build da interface usa Python 3 com
  Pillow para gerar o atlas a partir das fontes incluídas em `src/ui/assets/`.
  Se necessário, selecione o interpretador com `-DBTMANAGER_PYTHON=/caminho/python3`.
- O gerenciador e o plugin de diagnóstico trocam mensagens por
  `bt360_request.bin` e `bt360_reply.bin` no mesmo USB que recebe o log.
  A resposta informa o resultado da resolução das funções USB do kernel.
  O teste dessa troca no Xbox e a execução dos comandos Bluetooth continuam
  pendentes, assim como a associação USB e a integração com XamInput.

---

## 1. Hardware Alvo Já Identificado e Validado

| Componente | Detalhes Confirmados |
| :--- | :--- |
| **Console** | Xbox 360 E (exploit **ABadAvatar** + **XeUnshackle** + **DashLaunch** em RAM, dashboard `2.0.17559.0`) |
| **Adaptador Bluetooth USB** | **UGREEN** — `VID:PID = 2B89:8761` (**Realtek RTL8761BU**, USB 1.1 Full Speed 12 Mbps, `0xE0/0x01/0x01`) |
| **Endpoints do Dongle** | Control EP0, Interrupt IN `0x81` (MPS=16, interval=1), Bulk OUT `0x02` (MPS=64), Bulk IN `0x82` (MPS=64) |
| **Firmware Realtek** | `rtl8761bu_fw.bin` + `rtl8761bu_config.bin` (`27.814 bytes`, `fw version 0x09a98a6b`; ROM de fábrica responde `HCI_Reset` e `Read_Local_Version` sem firmware externo) |
| **Controles Testados** | Sony **DualShock 4** (`20:29:92:82:2F:67` e `20:29:92:81:82:73`, `CoD=0x002508`) |

---

## 2. Tudo que Já Foi Avançado e Validado

### Documentação e Pesquisa (`docs/` e `research/`)
- [x] Viabilidade técnica completa ([`docs/feasibility.md`](docs/feasibility.md)) — confirmando acesso às APIs `Usbd*` do `xboxkrnl.exe` (`17559`), papel real do `UsbdSecPatch` (não é pilha BT) e suporte a plugins `.xex` no `XeUnshackle`.
- [x] Arquitetura USB do Xbox 360 ([`docs/xbox360-usb.md`](docs/xbox360-usb.md)) — ordinais `740–759`, `UsbTrb`, `UsbControlTrb`, endianness Big-Endian PPC.
- [x] Transporte Bluetooth USB HCI ([`docs/bluetooth-hci.md`](docs/bluetooth-hci.md)) e compatibilidade de chipsets ([`docs/compatibility.md`](docs/compatibility.md)).
- [x] Arquitetura Híbrida recomendada ([`docs/architecture.md`](docs/architecture.md)) — plugin residente + app visual `BTManager.xex` via IPC.
- [x] Repositórios de referência clonados em `research/repos/` (ignorados no `.gitignore`): `UsbdSecPatch`, `hiddriver360`, `WirelessInput360`, `FreeMyXe`, `XeUnshackle`, `xsdk`.

### Código Implementado em `src/` (C11 puro, zero `malloc`, zero FPU/VMX)
- [x] **Core HCI** ([`src/hci/hci_core.h`](src/hci/hci_core.h), [`src/hci/hci_core.c`](src/hci/hci_core.c)):
  - Builders/parsers endian-safe para `HCI_Reset` (`0x0C03`), `Read_Local_Version_Information` (`0x1001`), `Read_BD_ADDR` (`0x1009`), `Set_Event_Mask` (`0x0C01`), `Write_Inquiry_Mode` (`0x0C45`), `Inquiry` (`0x0401`), `Inquiry_Cancel` (`0x0402`), `Create_Connection` (`0x0405`), SSP (`0x0C56`, `0x042B`, `0x042C`), e decodificação de `Extended Inquiry Result` (`0x2F`) com nome EIR.
- [x] **Transporte USB HCI** ([`src/transport/bt_usb_transport.h`](src/transport/bt_usb_transport.h), [`src/transport/bt_usb_transport.c`](src/transport/bt_usb_transport.c)):
  - Filtro `0xE0/0x01/0x01`, máquina de estados de inicialização, remontagem de eventos Interrupt IN fragmentados (8/16 bytes) e varredura deduplicada por `BD_ADDR`.
- [x] **Carregador de Firmware Realtek RTL8761BU** ([`src/chipset/rtl8761b.h`](src/chipset/rtl8761b.h), [`src/chipset/rtl8761b.c`](src/chipset/rtl8761b.c)):
  - Parser zero-alloc do formato EPATCH v1 (`"Realtech"`), seleção por `rom_version` (`0xFC6D`), patch da versão e fragmentação em chunks de 252 bytes (`0xFC20`).
- [x] **L2CAP HID-over-Bluetooth** ([`src/l2cap/l2cap.h`](src/l2cap/l2cap.h), [`src/l2cap/l2cap.c`](src/l2cap/l2cap.c)):
  - Sinalização `CID 0x0001` (`CONN_REQ/RSP`, `CONF_REQ/RSP`, `DISCONN_REQ/RSP`) para **HID Control (`PSM 0x0011`)** e **HID Interrupt (`PSM 0x0013`)**.
- [x] **Parser DualShock 4 + Remapeamento Customizável** ([`src/hid/ds4_bt.h`](src/hid/ds4_bt.h), [`src/hid/ds4_bt.c`](src/hid/ds4_bt.c)):
  - Decodifica relatórios Bluetooth `0xA1 0x01` e `0xA1 0x11` para `x360_gamepad_state_t` (com inversão de eixo Y) e tabela `bt_button_map_t` (15 botões Xbox 360 + inversão LT/RT).
- [x] **Gerenciador Multi-Controle, Link Keys, IPC e Wizard de Remapeamento** ([`src/manager/bt_manager.h`](src/manager/bt_manager.h), [`src/manager/bt_manager.c`](src/manager/bt_manager.c)):
  - Slots P1–P4, persistência de `Link Key` em formato INI (`Usb:\bt_devices.ini`), mailbox IPC (`bt_ipc_state_t`), modelo de navegação UI (`bt_ui_model_t`) e assistente 1-a-1 de remapeamento (`bt_remap_wizard_t`).
- [x] **Interface `BTManager.xex` (NXE / Guide-inspired)** ([`src/ui/bt_manager_app.c`](src/ui/bt_manager_app.c), [`src/ui/CMakeLists.txt`](src/ui/CMakeLists.txt)):
  - UI 720p sobre `xsdk` (`gpu.h`, `present.h`, `text.h`, `XamInputGetState`) com painéis de Slots P1–P4, Pareados, Busca e tela de Mapeamento 1-a-1.
- [x] **Esqueleto HAL + Plugin Xbox 360** ([`src/hal/xbox360_usbd.h`](src/hal/xbox360_usbd.h), [`src/hal/xbox360_usbd.c`](src/hal/xbox360_usbd.c), [`src/plugin/plugin_main.c`](src/plugin/plugin_main.c), [`src/plugin/CMakeLists.txt`](src/plugin/CMakeLists.txt)).

### Validações Reais Já Executadas no Linux (`src/linux_test/`)
- [x] **`make test`** passando 100% (`-Wall -Wextra -Werror -O2 -std=c11`):
  - `test_usb_transport` (perfis `2B89:8761`, `0A12:0001`, `33FA:0010`, `0BDA:8771`).
  - `test_l2cap_ds4` (handshake L2CAP + parser DS4 `0x11` + parser EPATCH `27814 bytes / 111 chunks`).
  - `test_manager_ui` (roundtrip `Link Key` INI, slots P1–P4, navegação/IPC e wizard de remapeamento 1-a-1).
- [x] **`usbdevfs_probe`**: comunicação USB crua direta com o dongle `2B89:8761` (EP0 Control + EP1 Interrupt IN + `HCI_Inquiry`).
- [x] **`ds4_live`**: pareamento SSP real (`NoInputNoOutput`), criptografia, abertura L2CAP `0x0011`/`0x0013`, `Feature 0x02` e recebimento de pacotes `A1 01` e `A1 11` (79 bytes) do **DualShock 4 real** via USB crua.

---

## 3. Tudo que Falta Fazer (Checklist para o PC x86 e Xbox 360)

### Fase A — Build PowerPC e Teste de UI no PC x86
- [x] **Compilar o toolchain `xsdk-gcc` no PC x86:**
  ```bash
  source build/xsdk-env.sh
  PREFIX="$XSDK_TOOLCHAIN" WORK="$PWD/build/xsdk-gcc-work" JOBS=12 \
    bash research/repos/xsdk/tools/toolchain/build.sh
  make -C research/repos/xsdk TOOLCHAIN="$XSDK_TOOLCHAIN/bin/powerpc-xsdk-elf-" \
    build/libxsdk.a build/libxsdk_plugin.a
  ```
- [x] **Compilar `BTManager.xex` e `bt360_proto.xex`** usando `cmake -DCMAKE_TOOLCHAIN_FILE=.../xsdk/cmake/xsdk.cmake`.
- [x] **Testar a tela principal no Xenia Canary (PC x86):** validar layout 720p, fontes, cores e navegação D-pad com o build de emulação.
- [ ] **Testar a tela de remapeamento com controle conectado.**

### Fase B — Integração do Plugin Residente (`bt360_proto.xex`)
- [x] **Pilha no plugin:** bulk IN/OUT, firmware RTL8761BU, L2CAP HID, dois ACL e a thread do plugin sem FPU/VMX.
- [x] **IPC com o BTManager** por `bt360_request.bin` / `bt360_reply.bin` em `Usb:\`.
- [x] **Link key e reconexão:** `Usb:\bt_devices.ini`, resposta `0x040B`, escuta de 20 s depois de página perdida e aceite do endereço gravado que entra sozinho.
- [x] **Injeção no XamInput:** `XInputdReadState` (486), `XamInputGetCapabilitiesEx` (685), `XamInputSetState` (402) e `XamUserBindDeviceCallback`. O ordinal 401 não é desviado. `GetKeystroke` (403) é copiado por inteiro; o Hud (409) só entra se o prólogo for seguro.

### Fase C — Validação no Xbox 360 E Real (ABadAvatar + XeUnshackle + Aurora)

Após carregar o plugin de diagnóstico, abra o `BTManager.xex` de `build/ui/`
com o mesmo pendrive conectado. A mensagem esperada é
`Plugin ativo. Aguardando vínculo USB.`. Se ela não aparecer,
confira `bt360_diag.log` e se `bt360_request.bin` e `bt360_reply.bin` foram
criados no pendrive.

Para analisar falhas, guarde os dois logs gerados pelos XEX mais recentes:

- `bt360_diag.log` na raiz do pendrive de diagnóstico. Registra a versão do
  kernel, o resultado de cada busca de função USB, a presença do ordinal 755
  (consulta apenas), os comandos recebidos e falhas ao responder.
- `BTManager.log` ao lado do aplicativo quando o local permite escrita, ou
  em um dos locais alternativos do xsdk. Registra a inicialização gráfica,
  comandos enviados, respostas e tempos limite na comunicação com o plugin.

O vínculo USB, o pareamento e a injeção já acontecem. O que o log precisa
mostrar no próximo boot é `body hooked` no ordinal 403 e a tela de perfil
respondendo ao DualShock e ao controle original.
- [x] **Teste 1 (Smoke):** No Xbox 360 E (kernel 17559), o app e a capa
  apareceram na Aurora, a UI abriu em 720p escalado para 1080p e o plugin
  resolveu todos os ordinais consultados, inclusive o 755. O gerenciador
  recebeu respostas do plugin para as solicitações de busca. Houve uma falha
  de escrita com recuperação e um tempo limite de resposta no fim do log.
  O UGREEN na USB frontal permaneceu offline, como esperado enquanto o
  vínculo USB estiver ausente.
- [x] **Teste 2 (Descoberta USB `0xE0/0x01/0x01`):** o UGREEN é aberto pelo plugin e o adaptador chega em pronto com o dongle já ligado no boot.
- [x] **Teste 3 (Bulk + firmware + dois DS4):** os dois controles sobem, recebem jogador e navegam a Aurora e o BTManager. O canal HID do segundo ainda precisa de um boot em que os dois loguem `hid: channels open`.
- [ ] **Teste 4 (tela nativa de perfil):** no xex `7784beb`, A e direcional do DualShock devem mover a lista "Entrar" quando o original não tem tecla, e o original deve continuar saindo dessa tela. Ainda não houve boot com esse xex.

---

## 4. Comandos Rápidos no PC x86

```bash
# Rodar os testes sem hardware (o firmware externo é opcional):
cd src/linux_test && make all && make test

# Opcional: testar uma imagem de firmware descompactada:
RTL_FIRMWARE=/caminho/rtl8761bu_fw.bin make test

# Opcional: integração com o índice HCI escolhido e permissões apropriadas:
make test-live HCI_INDEX=3

# Para recompilar os XEX a partir da raiz do repositório:
source build/xsdk-env.sh
cmake --build build/plugin
cmake --build build/ui

# Para compilar e abrir a interface no Xenia, a partir da raiz:
cmake -S src/ui -B build/ui-xenia -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/research/repos/xsdk/cmake/xsdk.cmake" \
  -DXSDK_TOOLCHAIN="$XSDK_TOOLCHAIN" -DBTMANAGER_XENIA=ON
cmake --build build/ui-xenia
build/xenia/run-xenia.sh --async_shader_compilation=false --hid=winkey \
  --keyboard_mode=1 --keybind_dpad_left=A --keybind_dpad_right=D \
  --keybind_dpad_up=W --keybind_dpad_down=S "$PWD/build/ui-xenia/BTManager.xex"
```

As ferramentas em `build/` e os repositórios em `research/repos/` não são
versionados; mantenha essas pastas para reutilizar o ambiente local.

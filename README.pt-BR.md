> 🇺🇸 **[Read in English](README.md)**

# Bluetooth no Xbox 360

Este projeto liga controles Bluetooth (**DualShock 4 / PS4**, **DualSense / PS5** e controles da família **Xbox One S / Elite 2 / Xbox Series X|S**) no Xbox 360 por um adaptador Bluetooth USB. O console passa a enxergar o controle como um controle de Xbox: a Aurora e os jogos recebem os botões, os analógicos, os gatilhos e a vibração. Até dois controles Bluetooth funcionam ao mesmo tempo. O controle original do Xbox, quando está ligado, continua no jogador 1.

A pasta [`xbox/`](xbox/) já traz os arquivos prontos. Não é preciso compilar nada para usar no console.

## O que dá para fazer

- Parear controles **DualShock 4 (PS4)**, **DualSense (PS5)** ou da família **Xbox (One S / Elite 2 / Series X|S)** pelo aplicativo Bluetooth e usá-los na Aurora e nos jogos.
- Jogar com até dois controles Bluetooth ao mesmo tempo, cada um num jogador (inclusive misturando modelos, como um DualShock 4 + um DualSense ou Xbox).
- Guardar até quatro controles pareados. Nos próximos boots, o controle gravado reconecta ao ligar (botão PS ou Xbox).
- Manter o controle original do Xbox 360 no jogador 1 e deixar os controles Bluetooth nos jogadores seguintes.
- Encaminhar a vibração que o jogo pede para os controles Bluetooth.
- Pedir o guia do Xbox pelo botão PS (ou botão Xbox).
- Achar qual controle é qual: LB e, no controle Bluetooth, segurar SHARE / Create / View.
- Trocar o jogador, desconectar ou esquecer um controle pela tela Bluetooth.
- **Tradução automática em 6 idiomas:** o app (`BTManager.xex`) e as notificações do plugin (`XNotify`) seguem automaticamente o idioma do sistema do Xbox 360 (**Português, Inglês, Espanhol, Francês, Alemão e Italiano**).
- **Compatível com qualquer dashboard:** funciona em **Aurora**, **Freestyle Dash (`default.xex`)**, **XeXMenu**, dashboard original (`dash.xex`) ou abrindo o **`BTManager.xex`** diretamente.
- **Auto-instalador 1-clique:** instala via **FTP** (informando o IP do Xbox) ou via **pendrive/HD USB** no PC — `install.bat` standalone no Windows (sem precisar de Python) ou `install.py` no Linux/macOS.
- Desligar sozinho um controle Bluetooth parado por 15 minutos. O botão PS/Xbox liga de novo.

## Requisitos

- Xbox 360 desbloqueado com **DashLaunch** (**ABadAvatar / XeUnshackle**, **RGH** ou **JTAG** no kernel retail `2.0.17559.0`), rodando **Aurora**, **Freestyle Dash**, **XeXMenu** ou dashboard original.
- Disco USB em FAT32 ou HD interno.
- Adaptador Bluetooth USB padrão (`0xE0/0x01/0x01`).
  - **Validado no Xbox 360:** UGREEN `2B89:8761` (Realtek RTL8761BU).
  - **Suporte genérico ativo (em validação pela comunidade):** dongles baratos Plug & Play sem firmware externo (CSR8510 / clones `0A12:0001`, Barrot `33FA:0010`, Actions `10D7:B012`) e outras marcas com chip Realtek RTL8761B/BU/A ou RTL8821C (como TP-Link UB500, Orico, Baseus e genéricos `0BDA:8771`). Adaptadores Intel (`8087:*`) não são suportados.
- Um ou dois controles Bluetooth suportados: **DualShock 4 (PS4)**, **DualSense (PS5)** ou **Xbox One S / Elite 2 / Xbox Series X|S** (BR/EDR e BLE/HOGP em adaptadores BT 4.0+).
- O controle original é opcional depois do pareamento. Na tela nativa de perfil ("Entrar") ele ainda é o caminho seguro: essa tela está em confirmação nesta versão.

Deixe de fora, ao mesmo tempo, o hiddriver360 e o X360Remap. Os dois também injetam controle e disputam a mesma leitura.

## Arquivos prontos

Baixe os arquivos na **[última Release](https://github.com/JoaoCarlosPereira/xbox360-bluetooth/releases/latest)** (ou na pasta [`xbox/`](xbox/)). São quatro arquivos:

| Arquivo | Tamanho | Para onde vai no Xbox |
| :--- | ---: | :--- |
| `bt360_proto.xex` | 196.608 B | `Usb:\Apps\BTManager\` |
| `BTManager.xex` | 1.323.008 B | `Usb:\Apps\BTManager\` |
| `rtl8761bu_fw.bin` | 44.484 B | `Usb:\bt_fw\` ou raiz de `Usb:\` |
| `rtl8761bu_config.bin` | 6 B | `Usb:\bt_fw\` ou raiz de `Usb:\` |

Os dois `.bin` são o firmware público do RTL8761BU (`rtl_bt/rtl8761bu_fw.bin` e `rtl8761bu_config.bin` do linux-firmware), sem alteração. O plugin procura o firmware primeiro em `Usb:\bt_fw\` e depois na raiz `Usb:\` (`\Device\Mass0\`). Adaptadores que não precisam de firmware externo (CSR8510, Barrot, Actions) funcionam sem copiar os `.bin`.

O `bt360_proto.xex` sobe com o console e fica residente. O `BTManager.xex` é o aplicativo "Bluetooth" que a Aurora abre quando você quer parear, desconectar ou esquecer.

## Instalação

### Opção A: Auto-Instalador (Recomendado — FTP ou USB)

- **Windows (sem precisar instalar Python):** Baixe o [`install.bat`](https://github.com/JoaoCarlosPereira/xbox360-bluetooth/releases/latest) e dê **duplo clique** (usa o PowerShell nativo do Windows).
- **Linux / macOS:** Execute o instalador em Python 3 (sem dependências externas):
  ```bash
  python3 scripts/install.py
  ```

O instalador permite escolher entre:
1. **FTP pela rede** — informe o IP do Xbox 360 (aperte **Enter** para porta padrão `21` e login `xboxftp`/`xboxftp`, com fallback automático para `xbox`/`xbox`) e escolha o volume (`Usb0` ou `Hdd1`).
2. **Pendrive / HD USB no PC** — conecte o disco do Xbox no computador e selecione o caminho.

Ele baixa e valida a última Release (`SHA256SUMS.txt`), copia todos os arquivos automaticamente, faz backup do seu `launch.ini` existente (`launch.ini.bak-...`) e registra o `bt360_proto.xex` no primeiro slot livre (`plugin1..plugin5`) do DashLaunch.

### Opção B: Instalação Manual

1. No computador, se o seu adaptador usar chip **Realtek** (como UGREEN RTL8761BU, TP-Link UB500 ou genéricos `0BDA:8771`), copie os `.bin` correspondentes para `Usb:\bt_fw\` (ou para a raiz do disco USB). Para adaptadores **CSR8510**, **Barrot** ou **Actions**, pule este passo.
2. Copie os dois `.xex` para `Usb:\Apps\BTManager\`. Crie a pasta se ela não existir.
3. No `launch.ini` que o DashLaunch já lê, na seção `[Plugins]`, use um slot livre:

```ini
[Plugins]
plugin1 = Usb:\Apps\BTManager\bt360_proto.xex
```

Se `plugin1` já aponta para outro plugin seu, use `plugin2`, `plugin3`, `plugin4` ou `plugin5`. Mantenha os plugins que você já usa.

4. Conecte o adaptador Bluetooth USB em qualquer porta USB e deixe-o ligado.
5. Ligue o Xbox pelo ABadAvatar, como de costume, e espere a Aurora abrir.
6. Fique na Aurora por cerca de 15 segundos. O disco USB pisca uma vez: o plugin rearma o barramento USB para o kernel entregar o adaptador que já estava conectado. Espere o aviso "Adaptador Bluetooth pronto".
7. Na Aurora, abra o aplicativo Bluetooth.

O plugin só entra na memória num boot completo. Trocar o `bt360_proto.xex` pede desligar e ligar de novo. O `BTManager.xex` atualiza ao sair com B e abrir o aplicativo outra vez.

## Parear um controle Bluetooth

1. No aplicativo, abra a aba **Buscar**.
2. Coloque o controle em modo de pareamento até o LED piscar rápido:
   - **PS4 (DualShock 4):** segure **SHARE + PS**.
   - **PS5 (DualSense):** segure **Create + PS**.
   - **Xbox (One S / Elite 2 / Series X|S):** ligue o controle e segure o botão **Sync** (na parte superior).
3. Aperte **Y**. A busca dura cerca de um minuto (em adaptadores BT 4.0+ busca controles Clássicos e BLE ao mesmo tempo).
4. Selecione o controle encontrado e aperte **A**.

O aviso de pareamento confirma o jogador atribuído. O endereço e as chaves ficam em `Usb:\bt_devices.ini`, criado pelo plugin. Nos boots seguintes, basta ligar o controle gravado: ele conecta sem abrir o aplicativo.

Com dois controles Bluetooth já ligados, a tela avisa "Limite de 2 controles BT ativos. Desconecte um primeiro." Desconecte um em Controles (X) para conectar outro que já esteja guardado. Um quinto controle novo é recusado.

## Limitações

- Esta versão atende **DualShock 4 (PS4)**, **DualSense (PS5)** e controles Bluetooth da família **Xbox (One S / Elite 2 / Xbox Series X|S)** em adaptadores Bluetooth USB padrão (`0xE0/0x01/0x01`). Teclado, mouse, fone e adaptadores Intel (`8087:*`) ficam de fora.
- **Status de validação:** DualShock 4 validado no console; **DualSense (PS5)** e **Xbox (BR/EDR e BLE/HOGP)** foram implementados e validados na suíte de testes automatizados e aguardam validação em hardware real pela comunidade. Controles Xbox BLE (Series X|S e One S/Elite 2 com firmware `5.11+`) exigem adaptador Bluetooth 4.0+.
- Até dois controles Bluetooth ficam ligados ao mesmo tempo. A biblioteca guarda quatro.
- Com o controle original ligado, ele permanece isolado no jogador 1 e os controles Bluetooth ocupam os jogadores seguintes (cada controle comanda apenas o seu próprio jogador).
- A tela nativa de perfil ("Entrar") e o guia do sistema pedem tecla, e esse caminho está nesta versão ainda sem um boot de confirmação. Se o controle Bluetooth não mover essa lista, use o controle original para sair dela.
- O rearme do USB acontece uma vez, cerca de 15 segundos depois que a dashboard está na tela (ou ~3 segundos ao abrir o `BTManager.xex` diretamente). Nesse instante os dispositivos USB caem e voltam. Deixe o adaptador e o disco no lugar.
- **Wi-Fi interno (360 S/E) caindo depois do boot:** o rearme reinicia todos os dispositivos USB, e o Wi-Fi interno é um deles. Se o Wi-Fi parar de funcionar com o plugin, crie um arquivo vazio `bt360_noreset.txt` na raiz do pendrive (ou do `Hdd:\`). O plugin deixa de rearmar o USB e não mexe no Wi-Fi, mas o adaptador Bluetooth só é reconhecido se for **espetado depois que a dashboard aparecer**. Apague o arquivo para voltar ao padrão. *(Experimental, ainda sem confirmação no console.)*
- Em adaptadores Realtek que exigem patch externo, sem os `.bin` em `Usb:\bt_fw\` (ou na raiz) o plugin avisa `"Firmware do adaptador ausente no USB."`.

## Logs de diagnóstico

Para depurar ou relatar um novo adaptador/controle, os logs são salvos em:
- `Usb0:\bt360_trace.log` e `Hdd1:\bt360_trace.log` — trace unificado (plugin + app)
- `Usb0:\bt360_diag.log` — log principal do plugin
- `Usb0:\Apps\BTManager\btmanager.log` — log da interface

## Código e notas de desenvolvimento

Compilado 100% com a toolchain open-source **xsdk** (GCC PowerPC, sem XDK proprietário da Microsoft). Quem for alterar o projeto parte de [`src/`](src/README.md). O handoff do que o console já mostrou está em [`STATUS.md`](STATUS.md). A pesquisa de USB, HCI e arquitetura está em [`docs/`](docs/feasibility.md).

## Licença

Licenciado sob a **GNU General Public License v3.0** — veja [`LICENSE`](LICENSE).

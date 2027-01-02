# Como instalar o SwitchU (Beta 1.5)
Siga na ordem e não pule nada. Os nomes entre **negrito** aparecem na tela exatamente assim, em inglês.

**Escolha o seu caso:**

| Você está assim | Faça |
|---|---|
| Já uso o SwitchU e quero a versão nova | [Parte A](#parte-a---atualizar-um-switchu-que-já-está-no-console) |
| Meu Switch já abre o Atmosphère, mas não tem o SwitchU | [Parte B](#parte-b---instalar-pela-primeira-vez) |
| O SD card é novo ou foi formatado | [Parte C](#parte-c---sd-card-novo), depois a Parte B |
| Algo deu errado | [Parte D](#parte-d---se-algo-der-errado) |

### Versões mínimas
| | Mínimo | |
|---|---|---|
| **Firmware** | **23.0.1** | Versões anteriores nunca foram testadas e não são suportadas |
| **Atmosphère** | **1.12.2** | Versões anteriores nunca foram testadas e não são suportadas |
| **Console** | Switch 1 que já abre o Atmosphère | Não serve para o Switch 2 |
| **Sistema** | emuMMC | Foi nele que o projeto foi feito e testado |

Para ver as suas: **Configurações do console** > **Console**. O número depois de `AMS` é o do Atmosphère.

> **A Beta 1.5 não funciona na firmware 23.6.0.** A parte que fica por trás do HOME Menu para de funcionar, e o console não chega a nenhum menu. Não atualize a firmware com o SwitchU no lugar do menu: antes, vá em **System** > **HOME Menu** > **Turn off and restart**. O suporte à 23.6.0, que exige no mínimo o Atmosphère 1.12.3, está sendo preparado para a próxima versão.

---

## Antes de tudo: baixe os arquivos no PC
1. Abra <https://github.com/devildevildevil/SwitchU>. A página é pública, não precisa de conta.
2. Clique no botão verde **Code** e depois em **Download ZIP**.
3. Clique com o botão direito no arquivo baixado e escolha **Extrair tudo**.
4. Abra a pasta extraída. Dentro dela existe uma pasta chamada **SD card**. É ela que importa.

### Como abrir o SD card no PC
Use **um** destes jeitos:
- **Leitor de cartão:** desligue o Switch por completo (segure o botão power por 3 segundos > **Power Options** > **Turn Off**), tire o SD card e coloque no PC.
- **Cabo USB:** entre no Hekate, toque em **Tools** > **USB Tools** > **SD Card** e ligue o cabo no PC.

O SD card aparece como um disco no Windows. Você sabe que é o certo quando vê as pastas `atmosphere`, `bootloader` e `switch` nele.

---

## Parte A - Atualizar um SwitchU que já está no console
São dois jeitos. O jeito 1 atualiza pela internet, e depois disso você nunca mais precisa tirar o SD card.

### Jeito 1 - Pela internet, com o SwitchU Updater
O Updater da versão 0.13 ainda não sabe atualizar o próprio SwitchU. Por isso, **só desta vez**, um arquivo precisa ser copiado à mão. Se o seu SwitchU já é a Beta 1 ou mais novo, pule para o passo 2.

**1. Copie um único arquivo**
1. No PC, abra `SD card` > `switch` > `switchu-updates`. Ali está o arquivo `switchu-updates.nro`.
2. No SD card do console, abra `switch` > `switchu-updates`.
3. Copie o arquivo do PC para lá e escolha **Substituir o arquivo no destino**.
4. Ejete o SD card com segurança, devolva ao console e ligue pelo **ATMOSPHERE**, como sempre.

**2. Atualize**
1. Com o Wi-Fi ligado, abra **System** > **SwitchU Updater**. Na versão 0.13 ele aparece como **Updates**.
2. Escolha **SwitchU and its apps** > **Update to Beta 1.5**. Se quiser atualizar também os outros homebrews, volte uma tela e use **Update everything**.
3. Espere terminar. Nada é trocado antes de todos os arquivos chegarem e serem conferidos.
4. Escolha **Close and open the new SwitchU**. Pronto.

**3. Confira:** em **System** > **System information**, a linha **SwitchU** diz **Beta 1.5**.

Nas próximas versões, basta o passo 2.

### Jeito 2 - Pelo PC
1. No PC, abra a pasta `SD card`.
2. Selecione **tudo o que está dentro dela** (Ctrl+A). Não selecione a pasta em si.
3. Copie para a raiz do SD card, ou seja, a primeira tela que aparece quando você abre o disco.
4. Quando o Windows perguntar, escolha **Substituir os arquivos no destino**.
5. Ejete o SD card com segurança e ligue o console.
6. Se **System** > **HOME Menu** oferecer **Turn on**, ligue de novo.

Home, configurações, saves e jogos continuam como estavam nos dois jeitos.

---

## Parte B - Instalar pela primeira vez
1. Faça os passos 1 a 5 do **Jeito 2** acima.
2. Confira se o SD card agora tem estes dois arquivos:
   - `switch/switchu/switchu.nro`
   - `ulaunch/bin/uMenu/main`

   Se eles estiverem dentro de outra pasta chamada `SD card`, você copiou a pasta em vez do conteúdo. Apague essa pasta do disco do console e refaça.
3. Ligue o console pelo **ATMOSPHERE**.
4. **Segure o botão R** e abra qualquer jogo instalado, sem soltar o R. Abre o Homebrew Menu.
5. Escolha **SwitchU**.
6. Vá em **System** > **HOME Menu** > **Turn on and restart**.
7. O console reinicia direto no SwitchU, e o botão HOME passa a voltar para ele.
8. Siga o guia que aparece na tela e conecte o Wi-Fi em **Settings** > **Internet** > **Choose a network**.
9. Vai usar emuladores? Escolha um jogo em **System** > **App memory**. Sem isso, os emuladores pesados não abrem.

### O que vem junto
| App | Para quê | Onde abrir |
|---|---|---|
| Boostchu | Overclock, com desligamento automático | System, ou um tile na Home |
| Cheatchu | Cheats offline | X em um jogo aberto > Cheats |
| Flipnotchu | Desenho e animação | Aba Switch |
| Activity Logbook | Horas de jogo | System |
| tico-nect | Baixa os emuladores do TICO | System |
| SwitchU Updater | Atualiza tudo pela internet | System |

### Antes de usar o overclock
- Ele começa **desligado** e volta a ficar desligado depois de cada restart.
- Todo overclock é por sua conta e risco. O console esquenta mais e a bateria acaba mais rápido.
- Se esquentar demais, a bateria ficar baixa ou algo travar com erro, ele se desliga sozinho e o SwitchU explica o motivo na Home.
- Comece com um jogo só, no dock, e veja a temperatura no Boostchu.

---

## Parte C - SD card novo
**Atenção: formatar apaga tudo, inclusive o emuMMC com seus jogos e saves.** Se o SD card já foi usado, copie antes para o PC as pastas `emuMMC`, `Nintendo`, `config`, `roms`, `retroarch`, `switch`, `JKSV` e `save`, se existirem.

1. **Formatar:** no Hekate, **Tools** > **Partition SD Card**, deixe o tamanho do emuMMC em 0, depois **Next Step** e **Start**.
2. **Pacote do CFW:** copie o **conteúdo** do pacote CNX 23.5.0-2 para a raiz do SD card. Ele vem **sempre antes** do SwitchU.
3. **Pastas salvas:** se você guardou alguma no PC, devolva agora. Se o Windows perguntar sobre arquivos de `atmosphere` ou `bootloader`, fique com os do pacote.
4. **emuMMC:** se você devolveu a pasta `emuMMC`, pule este passo. Se não, no Hekate, **emuMMC** > **Create emuMMC** > **SD File**. Demora de 20 a 40 minutos.
5. **Conferir:** em **emuMMC**, a tela precisa dizer **Enabled**.
6. Continue na **Parte B**.

---

## Parte D - Se algo der errado
Tente nesta ordem. Nada disso mexe em jogos ou saves.

| O que aconteceu | O que fazer |
|---|---|
| Tela preta ou travada | Segure o power por 12 segundos e ligue de novo |
| Quero o menu da Nintendo de volta | Segure **L e R** enquanto o console liga |
| O SwitchU não abre | Depois de três tentativas seguidas, o menu da Nintendo volta sozinho |
| Nem isso funcionou | No PC, apague **só** o arquivo `atmosphere/contents/0100000000001000/exefs.nsp` do SD card |
| A versão nova veio com problema | No Updater: **SwitchU and its apps** > **Put the previous version back** |
| O Updater da Beta 1 diz *Try again later* ou pede uma chave | É um limite do GitHub por hora. Espere uma hora e tente de novo. Da Beta 1.1 em diante isso não acontece mais |
| Suspeito do overclock | Apague a pasta `atmosphere/contents/00FF0000B0057C10` do SD card. O resto continua funcionando |

**Antes de atualizar o Atmosphère, o pacote ou o firmware:** vá em **System** > **HOME Menu** > **Turn off and restart**. Só ligue de novo depois de repetir a cópia do SwitchU.

Para eu investigar um problema, mande os arquivos `log.txt`, `log-previous.txt`, `log-tool.txt` e, se existir, `log-crash.txt`, da pasta `config/switchu` do SD card.

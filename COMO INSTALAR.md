# Como instalar o swiiSU (Beta 1.8)
Siga na ordem e não pule nada. Os nomes entre **negrito** aparecem na tela exatamente assim, em inglês.

**Escolha o seu caso:**

| Você está assim | Faça |
|---|---|
| Já uso o swiiSU, ou o antigo SwitchU, e quero a versão nova | [Parte A](#parte-a---atualizar-um-swiisu-que-já-está-no-console) |
| Meu Switch já abre o Atmosphère, mas não tem o swiiSU | [Parte B](#parte-b---instalar-pela-primeira-vez) |
| O SD card é novo ou foi formatado | [Parte C](#parte-c---sd-card-novo), depois a Parte B |
| Algo deu errado | [Parte D](#parte-d---se-algo-der-errado) |

### Versões mínimas
| | Mínimo | |
|---|---|---|
| **Firmware** | **23.0.1** | Versões anteriores nunca foram testadas e não são suportadas |
| **Atmosphère** | **1.12.2** | Versões anteriores nunca foram testadas e não são suportadas |
| **Console** | Switch 1 que já abre o Atmosphère | Não serve para o Switch 2 |
| **Sistema** | emuMMC | Foi nele que o projeto foi feito e testado |

| Sua firmware | Atmosphère, no mínimo | Situação |
|---|---|---|
| 23.0.1 | 1.12.2 | Testado no console em todas as versões até a Beta 1.5 |
| 23.5.0 | 1.12.2 | Preparado, ainda não testado num console |
| 23.6.0 | 1.12.3 | Preparado, ainda não testado num console |

A Beta 1.7 roda num console com a firmware 23.0.1 e o Atmosphère 1.12.3, também como HOME Menu. As novidades da Beta 1.8, o fileSU e o syncSU, foram testadas só no PC. Se algo der errado, segure **L e R** enquanto o console liga: o menu da Nintendo volta.

Para ver as suas: **Configurações do console** > **Console**. O número depois de `AMS` é o do Atmosphère.

> **O SwitchU Beta 1.5 e os mais antigos não podem ser o HOME Menu na firmware 23.6.0:** o console não chega a nenhum menu. Atualize primeiro para o swiiSU, abra-o uma vez e só depois atualize a firmware.

---

## Antes de tudo: baixe os arquivos no PC
1. Abra <https://github.com/devildevildevil/swiiSU>. A página é pública, não precisa de conta.
2. Clique no botão verde **Code** e depois em **Download ZIP**.
3. Clique com o botão direito no arquivo baixado e escolha **Extrair tudo**.
4. Abra a pasta extraída. Dentro dela existe uma pasta chamada **SD card**. É ela que importa.

### Como abrir o SD card no PC
Use **um** destes jeitos:
- **Leitor de cartão:** desligue o Switch por completo (segure o botão power por 3 segundos > **Power Options** > **Turn Off**), tire o SD card e coloque no PC.
- **Cabo USB:** entre no Hekate, toque em **Tools** > **USB Tools** > **SD Card** e ligue o cabo no PC.

O SD card aparece como um disco no Windows. Você sabe que é o certo quando vê as pastas `atmosphere`, `bootloader` e `switch` nele.

---

## Parte A - Atualizar um swiiSU que já está no console
São dois jeitos. O jeito 1 atualiza pela internet, e depois disso você nunca mais precisa tirar o SD card.

### Jeito 1 - Pela internet, com o swiiSU UPDATER
**1. De qual versão você vem?**

| Seu programa se chama | Faça |
|---|---|
| **swiiSU** ou **SwitchU** Beta 1.1 ou mais novo | Nada. Vá para o passo 2 |
| **SwitchU** Beta 1 | Vá para o passo 2. Se ele disser *Try again later*, espere uma hora e tente de novo |
| **SwitchU** 0.13 ou mais antigo | Use o [Jeito 2](#jeito-2---pelo-pc) |

O **SwitchU agora se chama swiiSU**. Ao atualizar, tudo passa sozinho para os nomes novos na primeira vez que ele abre: Home, configurações, contas, desenhos, cheats e cópias de saves. Não apague nem renomeie nada à mão.

| Antes | Agora |
|---|---|
| SwitchU | swiiSU |
| SwitchU Updater | swiiSU UPDATER |
| Boostchu | boostSU |
| Cheatchu | cheatSU |
| Flipnotchu | flipSU |
| Connect to TICO | tico-nect |
| Activity Logbook | o mesmo |

**2. Atualize**
1. Com o Wi-Fi ligado, abra **System** > **swiiSU UPDATER**. No SwitchU ele aparece como **SwitchU Updater**.
2. Escolha **swiiSU and its apps** (no SwitchU, **SwitchU and its apps**) > **Update to Beta 1.8**. Se quiser atualizar também os outros homebrews, volte uma tela e use **Update everything**.
3. Espere terminar. Nada é trocado antes de todos os arquivos chegarem e serem conferidos.
4. Escolha **Restart now**, ou **Close and open the new swiiSU** se for essa a opção que aparecer.

Na primeira abertura, tudo passa para os nomes novos, e a parte que fica por trás do HOME Menu também é trocada. Você não precisa ligar nada de novo.

**3. Confira:** em **System** > **System information**, a linha **swiiSU** diz **Beta 1.8**.

Nas próximas versões, basta o passo 2.

### Jeito 2 - Pelo PC
1. No PC, abra a pasta `SD card`.
2. Selecione **tudo o que está dentro dela** (Ctrl+A). Não selecione a pasta em si.
3. Copie para a raiz do SD card, ou seja, a primeira tela que aparece quando você abre o disco.
4. Quando o Windows perguntar, escolha **Substituir os arquivos no destino**.
5. Ejete o SD card com segurança e ligue o console.
6. Abra o swiiSU. Se ele já era o HOME Menu, continua sendo.

Home, configurações, saves e jogos continuam como estavam nos dois jeitos.

---

## Parte B - Instalar pela primeira vez
1. Faça os passos 1 a 5 do **Jeito 2** acima.
2. Confira se o SD card agora tem estes dois arquivos:
   - `switch/swiisu/swiisu.nro`
   - `ulaunch/bin/uMenu/main`

   Se eles estiverem dentro de outra pasta chamada `SD card`, você copiou a pasta em vez do conteúdo. Apague essa pasta do disco do console e refaça.
3. Ligue o console pelo **ATMOSPHERE**.
4. **Segure o botão R** e abra qualquer jogo instalado, sem soltar o R. Abre o Homebrew Menu. **Console recém-formatado, sem nenhum jogo?** Abra o **Álbum** no lugar do jogo: para estes passos é suficiente.
5. Escolha **swiiSU**.
6. Vá em **System** > **HOME Menu** > **Turn on and restart**.
7. O console reinicia direto no swiiSU, e o botão HOME passa a voltar para ele.
8. Siga o guia que aparece na tela e conecte o Wi-Fi em **Settings** > **Internet** > **Choose a network**.
9. Vai usar emuladores? Escolha um jogo em **System** > **App memory**. Sem isso, os emuladores pesados não abrem.

### O que vem junto
| App | Para quê | Onde abrir |
|---|---|---|
| boostSU | Overclock, com desligamento automático | System, ou um tile na Home |
| cheatSU | Cheats offline | X em um jogo aberto > Cheats |
| flipSU | Desenho e animação | Aba Switch |
| Activity Logbook | Horas de jogo | System |
| fileSU | Navegar no SD card: ler, renomear, mover, copiar e deletar | System |
| syncSU | Manter pastas iguais no console, no PC e no servidor, com o Syncthing | System |
| tico-nect | Baixa os emuladores do TICO | System |
| swiiSU UPDATER | Atualiza tudo pela internet | System |

### Como usar o syncSU
O outro lado precisa do [Syncthing](https://syncthing.net/downloads/), um programa gratuito para Windows, Linux, macOS, servidores e celulares.
1. No PC ou servidor, instale e abra o Syncthing. Se o Windows perguntar, permita a rede **privada**. A página dele abre no navegador, em `127.0.0.1:8384`.
2. No console, abra **System** > **syncSU** > **Choose your PC or server** e escolha o aparelho que aparecer. Não apareceu? Use **Type an address** com o IP do PC, ou **Paste it from a PC or phone** para colar o ID pelo navegador.
3. No PC, a página do Syncthing mostra que **Nintendo Switch** quer se conectar. Clique em **Adicionar dispositivo** e em **Salvar**.
4. No console, escolha a pasta. Os desenhos do flipSU, as cópias de saves, os jogos dos emuladores e as capturas de tela já aparecem como sugestão.
5. No PC, aceite a pasta, escolha onde ela fica e salve. Pronto.

- **PC, servidor e console:** conecte o console só ao servidor e compartilhe no servidor a mesma pasta com os dois. Assim o PC não precisa estar ligado junto com o console.
- A sincronização acontece **enquanto o syncSU está aberto**, e continua de onde parou.
- O que outro aparelho troca ou apaga fica guardado por 30 dias em `backup/syncsu`.
- Se a pasta aparecer vazia de repente, **nada é apagado no PC**: o syncSU pergunta antes.

### Como usar o fileSU
Na primeira vez ele mostra um aviso que você precisa ler e aceitar: **toda alteração feita por ele é por sua conta e risco.** Deletar pede duas confirmações, e não existe lixeira. Arquivos do sistema só podem ser lidos e copiados.

### Antes de usar o overclock
- Ele começa **desligado** e volta a ficar desligado depois de cada restart.
- Todo overclock é por sua conta e risco. O console esquenta mais e a bateria acaba mais rápido.
- Se esquentar demais, a bateria ficar baixa ou algo travar com erro, ele se desliga sozinho e o swiiSU explica o motivo na Home.
- Comece com um jogo só, no dock, e veja a temperatura no boostSU.

---

## Parte C - SD card novo
**Atenção: formatar apaga tudo, inclusive o emuMMC com seus jogos e saves.** Se o SD card já foi usado, copie antes para o PC as pastas `emuMMC`, `Nintendo`, `config`, `custom`, `backup`, `roms`, `retroarch`, `switch`, `JKSV` e `save`, se existirem.

1. **Formatar:** no Hekate, **Tools** > **Partition SD Card**, deixe o tamanho do emuMMC em 0, depois **Next Step** e **Start**.
2. **Custom firmware:** copie o **conteúdo** do pacote que você usa para a raiz do SD card. Ele vem **sempre antes** do swiiSU. Serve um pacote pronto, como o CNX, ou o Atmosphère puro, que já traz o Homebrew Menu. O swiiSU não precisa de nenhum outro arquivo.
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
| O swiiSU não abre | Depois de três tentativas seguidas, o menu da Nintendo volta sozinho |
| Nem isso funcionou | No PC, apague **só** o arquivo `atmosphere/contents/0100000000001000/exefs.nsp` do SD card |
| A versão nova veio com problema | No Updater: **swiiSU and its apps** > **Put the previous version back** |
| O Updater da Beta 1 diz *Try again later* ou pede uma chave | É um limite do GitHub por hora. Espere uma hora e tente de novo. Da Beta 1.1 em diante isso não acontece mais |
| Suspeito do overclock | Apague a pasta `atmosphere/contents/00FF0000B0057C10` do SD card. O resto continua funcionando |

### Atualizei o pacote e o swiiSU sumiu
O CNX Updater limpa o SD card antes de instalar: ele esvazia a pasta `config` e apaga o HOME Menu do swiiSU, sem mostrar isso na lista dele. Da Beta 1.7 em diante, nada se perde:
1. Abra o Homebrew Menu (pelo Álbum, ou segurando **R** ao abrir um jogo) e abra o **swiiSU** uma vez.
2. Ele devolve sozinho a sua Home, as imagens, os desenhos e as configurações.
3. Escolha **Restart now**. O console volta a ligar direto no swiiSU.

A cópia de segurança fica em `switch/swiisu/.keep` e em `backup/swiisu`. Na tela **Preservar arquivos do MicroSD** do CNX, marcar um item significa **remover**: não marque `swiisu`, `ulaunch`, `backup` nem `custom`.

**Antes de atualizar a firmware:** atualize primeiro o swiiSU e abra-o uma vez.

Para eu investigar um problema, mande os arquivos `log.txt`, `log-previous.txt`, `log-tool.txt` e, se existir, `log-crash.txt`, da pasta `config/swiisu` do SD card.

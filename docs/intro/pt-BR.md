# Suzerain Save Studio

🌐 [Escolher idioma](../../README.md#languages)

Antes, quando queria mudar alguma coisa nas minhas partidas de *Suzerain*, eu quase sempre mexia no arquivo de save. A cada mudança, tinha que carregar a partida duas vezes. Cansei disso e fiz este editor. Com ele, dá para editar os saves e ajustar os recursos durante o jogo. Depois de ativar a prévia das escolhas, passe o cursor sobre uma opção e dê um toque na tecla Ctrl para ver os efeitos diretos conhecidos daquela escolha. O editor também tem outros pequenos recursos. [Se tiver alguma sugestão, vou gostar de ouvir.](https://github.com/lingjieheti/suzerain-save-studio/issues)

**[Baixar a versão preliminar 0.27.0 para Windows 10/11 (x64)](https://github.com/lingjieheti/suzerain-save-studio/releases/download/v0.27.0/SuzerainSaveStudio-0.27.0-Live-Preview-win-x64.zip)**

**v0.27.0 · Build 220**

The Neutral Lens inclui 37 campos frequentes, como orçamento de TV, patrimônio pessoal, estresse, audiência e relacionamentos. Abra o terceiro exemplo para testar as alterações.

Na janela de seleção de saves ou no editor, abra **Aparência**. Você pode combinar qualquer um dos quatro temas de cor com o acabamento **Transparente**, **Fosco** ou **Opaco**.

O grupo à esquerda permite recarregar o save atual ou abrir a pasta dele. O grupo à direita serve para trocar de save. [Compare as barras de ferramentas](../images/file-toolbar.png)

Pressione **Ctrl+F8** para consultar a pontuação interna de opinião pública da campanha, quando disponível. No editor de arquivos salvos, pesquise `PO` para encontrar esse valor.

Ative a prévia das escolhas no painel **Ctrl+F8** e feche o painel. Posicione o cursor sobre uma opção e pressione e solte a tecla **Ctrl** da esquerda ou da direita para ver os efeitos. Pressione a tecla novamente ou afaste o cursor para fechar a prévia. Para comparar outra opção, posicione o cursor sobre ela e pressione Ctrl. O recurso vem desativado. Algumas consequências dependem do desenrolar da história.

## Editar uma partida salva

Na busca de campos, você pode digitar sem acentos. Nos exemplos de Sordland e Rizia, `orcamento` encontra os três campos de orçamento. Para localizar o patrimônio pessoal em Sordland, digite `patrimonio pessoal`. Na seleção de saves, essa busca também funciona com nomes de campanhas e arquivos.

1. Extraia o ZIP e abra `SuzerainSaveStudio.exe`. Você pode experimentar o editor com um dos dois exemplos incluídos.
2. Para editar sua própria partida, salve o progresso e feche o jogo. Abra o arquivo no editor, procure o campo que deseja alterar e digite o novo valor. Você pode marcar como favoritos os campos que consulta com frequência.
3. Confira os valores antigos e novos na prévia das alterações. Salve uma cópia ou substitua o arquivo original. Depois, carregue a partida editada pelo menu principal do jogo.

O complemento opcional para a versão da Steam requer **BepInEx 6 IL2CPP**. Depois de instalá-lo, pressione **Ctrl+F8** durante a partida para abrir o painel em inglês ou chinês. Em Sordland, você pode ajustar o orçamento do governo e o patrimônio pessoal. Em Rizia, pode alterar o orçamento, a autoridade e a energia. No editor de desktop em português, alguns campos avançados mantêm o nome interno do jogo.

<a name="support"></a>

## Apoiar o projeto

Se o editor facilitou suas partidas e você quiser me pagar um café, agradeço o apoio!

[Ver formas de pagamento](../../SPONSOR.md) — Código de gorjeta do WeChat · PayPal · USDT

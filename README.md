# Última Carga · Protótipo para Unreal Engine 5

## Abrir no Windows

1. Extraia o ZIP. Abra `UltimaCarga.uproject` com sua instalação do Unreal Engine 5. Se o Windows não associar o arquivo, abra o Unreal Editor e selecione o projeto pelo navegador de projetos.
2. Quando o Unreal pedir para compilar o módulo UltimaCarga, aceite. A instalação do Visual Studio precisa incluir Game development with C++ e um Windows SDK compatível com sua versão do Unreal.
3. Aguarde o editor abrir. Na primeira abertura, ele importa e salva os modelos automaticamente.
4. Pressione **Play** e clique na janela do jogo para capturar o teclado. O GameMode monta a sala quando a partida começa.

## Jogar

- Robô amarelo: WASD. Perto do painel amarelo, segure E para abrir a porta e mantê-la aberta. A energia diminui enquanto E está acionando o painel.
- Robô azul: setas. Passe pela porta, encoste na bateria e volte para perto do painel para restaurar a energia.
- Depois da entrega, leve os dois robôs até a porta verde. Pressione R para reiniciar.

O protótipo usa cooperação local em um teclado e uma câmera compartilhada. A pasta SourceAssets contém os modelos FBX e o Blender editável da maquete original. O editor gera os assets ausentes ao abrir o projeto; os assets existentes são reaproveitados. A lógica da partida está em Source/UltimaCarga/CargaGameMode.cpp.

Os FBX foram gerados no Blender. A compilação, a importação e o teste de jogo ainda precisam ser executados no Unreal para confirmar o funcionamento.

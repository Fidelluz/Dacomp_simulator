# Especificação da Implementação

> [!CAUTION]
> - Você <ins>**não pode utilizar ferramentas de IA para escrever esta
>   especificação**</ins>

> [!WARNING]
> - Após a entrega da primeira versão completa, esta especificação não
>   poderá ser alterada. A implementação final deverá corresponder ao que
>   estiver descrito neste arquivo.

## Integrantes da dupla

- **Aluno 1 - Nome**: Fidel Antônio Silva Luz
- **Aluno 1 - Cartão UFRGS**: 00242315

- **Aluno 2 - Nome**: Heitor Lima Pedroso
- **Aluno 2 - Cartão UFRGS**: 00601416

## Detalhes do que será implementado

- **Título do trabalho**: Dacomp Simuator
- **Parágrafo curto descrevendo o que será implementado**: Simulador de sinuca 3d, contendo modos de jogo normal, desafios, simulação de de jogadas verticais popularmente "cabritos" e efeitos de giro e replay

## Especificação visual

### Vídeo - Link

> [!IMPORTANT]
> - Coloque aqui um link para um vídeo que mostre a aplicação gráfica
>   de referência que você vai implementar. **Sua implementação deverá
>   ser o mais parecido possível com o que é mostrado no vídeo (mais
>   detalhes abaixo).**
> - **Você não pode escolher como referência: (1) algum trabalho realizado
>   por outros alunos desta disciplina, em semestres anteriores. (2) Minecraft.**
> - Por exemplo, você pode colocar um vídeo de um jogo que você gosta,
>   e seu trabalho final será uma re-implementação do jogo.
> - O vídeo pode ser um link para YouTube, Google Drive, ou arquivo mp4 dentro
>   do próprio repositório. Mas, garanta que qualquer um tenha
>   permissão de acesso ao vídeo através deste link.

<mark>`<preencher>`</mark>
https://youtu.be/hc0FrxQ3W7Q ideia para o modo desafio
https://www.instagram.com/reel/DdquiooNBpU/?stkn=MTduc3Q1d2o2eWtpaw== 

### Vídeo - Timestamp

> [!IMPORTANT]
> - Coloque aqui um **intervalo de ~30 segundos** do vídeo acima, que
>   será a base de comparação para avaliar se o seu trabalho final
>   conseguiu ou não reproduzir a referência.

- **Timestamp inicial**: <mark>`0:00`</mark>
- **Timestamp final**: <mark>`0:07`</mark>

- **Timestamp inicial**: <mark>`0:00`</mark>
- **Timestamp final**: <mark>`0:30`</mark>

### Imagens

> [!IMPORTANT]
> - Coloque aqui **três imagens** capturadas do vídeo acima, que você
>   irá usar como ilustração para as explicações que vêm abaixo.
> - As imagens devem estar armazenadas neste repositório, no diretório
>   `images/spec/`, com os nomes `image1`, `image2` e `image3`.
> - Cada imagem deve usar o formato `.jpg` ou `.png`. Ajuste a extensão
>   nos vínculos abaixo para que corresponda ao arquivo armazenado.
> - Escolha imagens que correspondam a momentos do intervalo indicado
>   acima ou que sejam relevantes para a comparação com a implementação.

#### Imagem 1

- **Descrição**: Visão geral da mesa com o taco apontando para a próxima tacada, mostra a disposição das bolas num modo de jogo normal e as bolas paradas após a tacada inicial

![Imagem 1](imagens/spec/image1.jpg)

#### Imagem 2

- **Descrição**: Visão da mesa antes da jogada inicial, a bola branca está sendo posicionada e as numeradas estão organizadas em losango

![Imagem 2](imagens/spec/image2.jpg)

#### Imagem 3

- **Descrição**: Exemplo do modo desafio: Jogar a bola branca, acertando a bola especificada sem acertar as outras ou o taco que está na mesa

![Imagem 3](imagens/spec/image3.jpg)

## Especificação textual

Para cada um dos requisitos abaixo (detalhados no [Enunciado do Trabalho final - Moodle](https://moodle.ufrgs.br/mod/assign/view.php?id=6302370)), escreva um parágrafo **curto** explicando como este requisito será atendido, apontando itens específicos do vídeo/imagens que você incluiu acima que atendem estes requisitos.

### Malhas poligonais complexas

Usaremos modelos geométricos tridimensionais formados por malhas triangulares carregados de arquivos externos para compor o cenário mostrado na Imagem 2: a mesa de sinuca completa com as caçapas, as esferas das bolas, o taco de sinuca, o cenário de fundo, além de objetos que servirão como obstáculos no modo desafio, como garrafas e o taco.

### Transformações geométricas controladas pelo usuário

O jogador controlará diretamente o taco visto na Imagem 1 por meio do mouse e do teclado. Será possível girar o taco horizontalmente ao redor da bola branca para definir a direção da mira, ajustar a inclinação vertical da ponta para aplicar efeito de cabrito e puxar o taco para trás e para frente ao longo do eixo de mira para dosar a força da tacada. Em situações de penalidade com bola na mão, o usuário também poderá transladar a bola branca para qualquer lugar do semicírculo

### Diferentes tipos de câmeras

Teremos dois modos de visualização alternáveis pelo teclado durante o jogo. O primeiro é uma câmera livre em primeira pessoa que permite andar em volta da mesa com as teclas de movimentação e direcionar a visão com o mouse, similar ao enquadramento aberto da Imagem 1. O segundo modo é uma câmera orbital do tipo look-at com ponto de mira fixado no centro da bola branca, permitindo girar em torno dela com o mouse para mira a tacada

### Instâncias de objetos

Como todas as bolas de sinuca compartilham a mesma geometria esférica, a malha da esfera será carregada uma única vez na memória de vídeo e desenhada dezesseis vezes por quadro. Para cada bola na mesa aplicaremos uma matriz de modelo independente que calcula sua posição no espaço e sua rotação de rolamento, variando apenas o índice da textura vinculada. Esse mesmo princípio de instanciamento será aplicado para desenhar mais de um taco na cena

### Testes de intersecção

Faremos o teste analítico de distância esfera contra esfera para calcular as batidas e o repasse de movimento entre as bolas . Também calcularemos a colisão esfera contra plano para as batidas das bolas nas seis tabelas laterais e o impacto vertical no tampo da mesa quando uma bola sobe no ar durante um cabrito e volta a quicar no pano. Da maneira similar haverá o teste de ponto contra cilindro para verificar a queda das bolas nas seis caçapas e a colisão da ponta do taco com a bola branca.

### Modelos de Iluminação em todos os objetos

Combinaremos duas abordagens de iluminação para recriar os materiais das imagens. Nas bolas de resina, no acabamento das caçapas usaremos iluminação Blinn-Phong com interpolação de normais por fragmento, produzindo o ponto de brilho especular concentrado e nítido visível na referência. No pano verde da mesa e nas paredes de tijolos, que são superfícies foscas e sem reflexo intenso, usaremos iluminação difusa de Lambert calculada por vértice com interpolação de Gouraud

### Mapeamento de texturas em todos os objetos

Todos os objetos da cena terão suas cores definidas por texturas aplicadas via coordenadas UV, seguindo a estética das imagens 2 e 3: teremos arquivos de textura individuais com a numeração e faixas das bolas, textura de tecido verde para a superfície da mesa, textura de madeira escura para as bordas e tacos, textura de madeira clara em tábuas para o chão e textura de alvenaria para as paredes de tijolos

### Movimentação com curva Bézier cúbica

Implementaremos um modo de câmera de replay que pode ser disparado após jogadas marcantes ou na abertura da partida. Nesse modo, a posição da câmera se desloca suavemente pelo espaço ao longo de uma trajetória tridimensional curva definida por uma curva de Bézier cúbica com quatro pontos de controle, mantendo o olhar voltado para o centro da mesa enquanto percorre o trajeto

### Animações baseadas no tempo ($\Delta t$)

A movimentação de todos os elementos dinâmicos da aplicação levará em conta o tempo decorrido entre os quadros. Isso inclui a velocidade das bolas, a desaceleração provocada pelo atrito no feltro, a aceleração da gravidade puxando a bola para baixo durante o salto de uma jogada vertical, o giro acumulado das esferas conforme rolam pela mesa, a velocidade de movimento das câmeras e o avanço do parâmetro de interpolação da curva de Bézier. Com isso a física e as animações se comportam de forma idêntica em qualquer taxa de quadros

### Funcionalidade extra obrigatória

> [!IMPORTANT]
> - Descreva a funcionalidade extra relacionada à Computação Gráfica
>   que será implementada.
> - Esta funcionalidade também deverá ser documentada no arquivo
>   `README.md` da entrega final.

A funcionalidade extra será a projeção de sombras planares das bolas e do taco sobre o plano da mesa, elemento que se destaca na imagem 3 onde os objetos projetam sombras no pano da mesa. Usando uma matriz de projeção achatada calculada a partir da posição da lâmpada do salão em relação ao tampo, faremos uma segunda passagem de desenho para projetar essas sombras. Esse recurso visual será visto no cabrito, onde a separação entre a bola e sua própria sombra no pano serve para dar a ideia de altura e profundidade para o jogador

## Limitações esperadas

> [!IMPORTANT]
> - Coloque aqui uma lista de detalhes visuais ou de interação que
>   aparecem no vídeo e/ou imagens acima, mas que você **não pretende
>   implementar** ou que você **irá implementar parcialmente**.
> - Para cada item, **explique por que** não será implementado ou por
>   que será implementado parcialmente.

1- Diferença entre o vídeo e a aplicação: O vídeo YouTube mostra somente uma animação curta das bolas caindo e se acomodando na mesa, sem simular uma partida real nem exibir tacadas. Usaremos essa mídia estritamente como guia da organização do modo de desafios, onde as bolas serão posicionadas para a tacada
2- Caçapas: As caçapas possuem redes trançadas penduradas e cantos com ângulo de 45°, isso pode ser difícil  de programar. Para evitar erros e glitches visuais, representaremos as caçapas com aberturas cilíndricas mais limpas nas tabelas, desativando a bola assim que ela cruzar o raio de captura.
3- Sombras: A cena de referência possui auto-sombreamento complexo da mesa nas paredes e em suas próprias pernas. Nossa implementação de sombra planar focará nas bolas e no taco sobre a superfície útil da mesa e o chão, garantindo alto desempenho em tempo real e evitando projeções fora dos limites dos planos principais.
4- Efeitos avançados de rotação lateral: Embora a sinuca real conte com efeitos laterais complexos de curva provocados pelo atrito do giz no tecido, focaremos na colisão elástica tridimensional limpa, no rolamento natural proporcional ao deslocamento e no impulso vertical da jogada de cabrito, deixando efeitos laterais contínuos de trajetória simplificados para extra caso as outras funcionalidades sejam implementadas sem maiores problemas


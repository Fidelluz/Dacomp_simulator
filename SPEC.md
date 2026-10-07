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

> Comentário Professor: Descrevam as regras do modo normal e do modo desafio para deixar claro qual será o objetivo e qual lógica não trivial será implementada.

> Comentário Professor: Os "efeitos de giro" precisam ser detalhados. Especifiquem como a velocidade angular da bola, o atrito com a mesa e o efeito do giro sobre sua trajetória serão modelados.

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

- **Timestamp inicial**: <mark>`<preencher>`</mark>
- **Timestamp final**: <mark>`<preencher>`</mark>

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

- **Descrição**: <mark>`<preencher>`</mark>

![Imagem 1](images/spec/image1.jpg)

#### Imagem 2

- **Descrição**: <mark>`<preencher>`</mark>

![Imagem 2](images/spec/image2.jpg)

#### Imagem 3

- **Descrição**: <mark>`<preencher>`</mark>

![Imagem 3](images/spec/image3.jpg)

> Comentário Professor: O `SPEC.md` está incompleto. Escolham claramente qual será o vídeo de referência principal, indiquem um intervalo de aproximadamente 30 segundos e adicionem as três imagens de referência com suas respectivas descrições. Os vídeos escolhidos não estão bons. Escolham outro mais completo e com mais detalhes visuais.

## Especificação textual

Para cada um dos requisitos abaixo (detalhados no [Enunciado do Trabalho final - Moodle](https://moodle.ufrgs.br/mod/assign/view.php?id=6302370)), escreva um parágrafo **curto** explicando como este requisito será atendido, apontando itens específicos do vídeo/imagens que você incluiu acima que atendem estes requisitos.

> Comentário Professor: Preencham todas as seções de requisitos técnicos antes da revisão. Atualmente malhas, transformações, câmeras, instâncias, colisões, iluminação, texturas, Bézier, animações baseadas no tempo e funcionalidade extra não estão especificadas.

### Malhas poligonais complexas
<mark>`<preencher>`</mark>

### Transformações geométricas controladas pelo usuário
<mark>`<preencher>`</mark>

### Diferentes tipos de câmeras
<mark>`<preencher>`</mark>

### Instâncias de objetos
<mark>`<preencher>`</mark>

### Testes de intersecção
<mark>`<preencher>`</mark>

> Comentário Professor: Como a proposta inclui jogadas verticais, expliquem como será feita a física tridimensional das bolas. Esse tipo de jogada exige considerar deslocamento vertical, gravidade e colisões tridimensionais, e não apenas movimentação no plano da mesa.

### Modelos de Iluminação em todos os objetos
<mark>`<preencher>`</mark>

### Mapeamento de texturas em todos os objetos
<mark>`<preencher>`</mark>

> Comentário Professor: A rotação visual das bolas deve ser consistente com sua translação, evitando que as texturas aparentem deslizar sobre a superfície durante o rolamento. As bolas devem ter texturas com números.

### Movimentação com curva Bézier cúbica
<mark>`<preencher>`</mark>

### Animações baseadas no tempo ($\Delta t$)
<mark>`<preencher>`</mark>

> Comentário Professor: Toda a física das bolas deve ser baseada no tempo, incluindo translação, rotação, gravidade, atrito e demais efeitos previstos.

### Funcionalidade extra obrigatória

> [!IMPORTANT]
> - Descreva a funcionalidade extra relacionada à Computação Gráfica
>   que será implementada.
> - Esta funcionalidade também deverá ser documentada no arquivo
>   `README.md` da entrega final.

<mark>`<preencher>`</mark>

> Comentário Professor: Surigo que implementem sombra das bolinhas na mesa como funcionalidade extra, para que o jogo 3D tenha a sensação correta de profundidade e posição das bolas.

## Limitações esperadas

> [!IMPORTANT]
> - Coloque aqui uma lista de detalhes visuais ou de interação que
>   aparecem no vídeo e/ou imagens acima, mas que você **não pretende
>   implementar** ou que você **irá implementar parcialmente**.
> - Para cada item, **explique por que** não será implementado ou por
>   que será implementado parcialmente.

<mark>`<preencher>`</mark>

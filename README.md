# Jogo de plataforma para Mega Drive

Jogo de plataforma 2D desenvolvido em C com o SGDK por Carlos Miguel dos Santos Filho, como parte do Trabalho de Conclusão de Curso em Ciência da Computação da UTFPR, campus Campo Mourão.

O jogo tem três fases com moedas, inimigos e pontos de retorno. A segunda fase introduz buracos e espinhos, e a terceira acrescenta canhões.

## Compilar e jogar no Windows

Use o SGDK 2.11 e disponibilize o Java no `PATH` para o ResComp. O script procura o SGDK em `D:/sgdk211` por padrão. Ajuste `GDK` para o caminho da sua instalação e execute na raiz deste repositório, no PowerShell:

```powershell
$env:GDK = 'D:/sgdk211'
.\build.ps1
```

Abra `out/rom.bin` em um emulador de Mega Drive. Para compilar a versão de depuração, execute `.\build.ps1 -DebugBuild`.

## Controles

| Controle | Ação |
| --- | --- |
| Esquerda / direita | Mover o personagem. |
| A + esquerda / direita | Correr. |
| B | Pular. Soltar o botão durante a subida reduz a altura do salto. |
| Baixo + B | Descer por uma plataforma unidirecional. |
| Start | Iniciar a partida na tela de título ou alternar a pausa durante o jogo. |

## Estrutura do projeto

| Diretório | Conteúdo |
| --- | --- |
| [`src/`](src/) e [`inc/`](inc/) | Código-fonte e cabeçalhos do jogo. |
| [`art/`](art/) | Arquivos de arte do projeto. |
| [`res/`](res/) | Mapas do Tiled, imagens, áudio e a declaração de recursos `resources.res`. |
| [`tools/`](tools/) | Scripts para gerar e testar os dados de colisão dos mapas. |

O `makefile` gera os dados de colisão a partir das propriedades dos mapas do Tiled. O ResComp processa os recursos declarados em `res/resources.res` para integrá-los à ROM.

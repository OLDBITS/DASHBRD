Desenvolva um programa para MSX2 que exiba um painel de clima, horário e calendário em SCREEN 7. A rede será acessada pela placa PICO+ com Wi-Fi e driver compatível com TCP/IP UNAPI.

Antes de iniciar o código ler a skill de projetos.

Imagem de referencia : "C:\FTP\MSX2_SDCC\PROJETOS\DASHBRD\dashbrd.png"

O resultado deve incluir:
1. O programa funcional para MSX2.
2. A imagem mockup em SCREEN 7 no tamanho nativo.
3. Os padrões reutilizáveis dos ícones meteorológicos.
4. Uma documentação curta sobre configuração, uso, limitações e conversão da arte.
5. Usar a FONTC128.MAC para todo o texto do programa.

CONTEXTO DE HARDWARE E REDE

- O computador alvo é um MSX2 com SCREEN 7, resolução gráfica de 512 × 212 pixels e até 16 cores simultâneas.
- A conexão Wi-Fi é fornecida pela PICO+ e acessada pelo programa por meio de TCP/IP UNAPI.
- Não presuma que toda implementação UNAPI oferece os mesmos recursos. Na inicialização, localize a implementação e verifique a versão e as funções disponíveis.
- Verifique especialmente se a implementação oferece DNS, conexões TCP e HTTPS/TLS. O suporte a TLS não é universal.
- Não implemente TLS do zero no MSX. Se a PICO+ não oferecer uma solução HTTPS utilizável, proponha uma alternativa compatível, como um serviço intermediário simples na rede local. Nesse caso, documente claramente que o tráfego entre o MSX e o intermediário deve ser protegido ou restrito à rede confiável.
- Isole as chamadas de rede em um módulo substituível. A lógica da interface não deve depender diretamente da implementação específica da PICO+.

FLUXO DO PROGRAMA

1. Inicialização
- Configurar SCREEN 7 e carregar a paleta de 16 cores.
- Inicializar o teclado e o driver TCP/IP UNAPI.
- Verificar a presença de Wi-Fi, endereço de rede, DNS e conectividade.
- Mostrar o estado da conexão no painel LOCATION / NETWORK.
- Não travar a interface enquanto aguarda rede ou resposta da API.

2. Entrada do usuário
- Solicitar o CEP/ZIP CODE e o país.
- Aceitar letras e números, pois formatos postais variam entre países.
- Limitar e validar o tamanho da entrada antes de montar qualquer requisição.
- O país deve ser selecionável por nome ou código ISO 3166-1 alpha-2, como BR, US ou PT.
- Armazenar a última combinação válida de CEP/ZIP e país, para reutilizá-la na próxima execução.
- Oferecer comandos simples, visíveis no rodapé, para editar a localização, atualizar os dados e sair.

3. Localização por CEP/ZIP
- Consultar um serviço de geocodificação que aceite código postal e devolva país, cidade/região, latitude, longitude e fuso horário IANA.
- O Open-Meteo Geocoding API pode ser usado como implementação inicial: a busca aceita nome de local ou código postal e retorna coordenadas e fuso horário. Pesquise pelo código postal e confirme que o país retornado corresponde ao país informado. [Documentação da Geocoding API](https://open-meteo.com/en/docs/geocoding-api)
- CEPs/ZIPs podem corresponder a mais de uma localidade. Se houver resultados ambíguos, apresente uma lista curta para o usuário escolher; não selecione silenciosamente um resultado possivelmente errado.
- Se a API não encontrar o código, preserve a tela e mostre “LOCATION NOT FOUND”.
- Não invente coordenadas, fuso ou clima quando a consulta falhar.

4. Consulta do clima
- Usar latitude e longitude obtidas na geocodificação.
- Solicitar temperatura atual, código meteorológico WMO, probabilidade de chuva quando disponível e máximas/mínimas do dia.
- Solicitar unidades Celsius e usar o fuso horário da localidade para datas e períodos diários.
- Atualizar o clima ao iniciar, quando o usuário pedir e em intervalo configurável. Não fazer requisições repetidas em sequência.
- Mostrar a hora da última atualização.
- Em caso de erro, manter os dados anteriores e identificá-los como desatualizados; se não houver dados anteriores, exibir “--” e uma mensagem curta de indisponibilidade.
- A Forecast API do Open-Meteo aceita coordenadas, variáveis atuais, variáveis diárias e o fuso horário solicitado. [Documentação da Forecast API](https://open-meteo.com/en/docs)

5. Horário local, relógio mundial e calendário
- Usar o fuso IANA retornado pela geocodificação para mostrar o horário e a data local da localização escolhida.
- Não calcular fusos com um deslocamento UTC fixo: alguns lugares mudam de horário sazonalmente.
- Manter um painel com os horários de oito cidades: Brasília, Washington, Londres, Paris, Moscou, Abu Dhabi, Nova Délhi e Tóquio.
- Exibir o nome curto da cidade e o horário local. Se houver espaço, mostrar também o deslocamento UTC calculado para a data atual.
- Atualizar o relógio periodicamente sem repetir chamadas de clima.
- O calendário deve acompanhar a data atual da localização selecionada, com destaque para o dia de hoje.

6. Robustez
- Definir limites para tamanho de resposta e tempo de espera.
- Tratar falhas de Wi-Fi, DNS, TCP, HTTP, JSON inválido, resposta vazia, limite de requisições e geocodificação ambígua.
- Encerrar conexões TCP após cada consulta e liberar buffers.
- Evitar que uma resposta parcialmente recebida seja interpretada como JSON completo.
- Não sobrescrever dados válidos com zeros ou valores inventados após um erro.
- Exibir mensagens curtas e compreensíveis, por exemplo: “WIFI OFFLINE”, “DNS ERROR”, “NO DATA” e “UPDATE FAILED”.
- Manter a interface utilizável enquanto o programa aguarda a rede.

ARQUITETURA DO SOFTWARE

Montar a GUI usando elementos de de molduras, conceitos de VISOR do projeto C:\FTP\MSX2_SDCC\PROJETOS\OPL4_SAMPLER como referencia para a screen do programa.

Separar o programa em módulos conceituais:
- SCREEN: paleta, desenho de painéis, textos, ícones e atualização de regiões da tela.
- INPUT: edição do CEP/ZIP, país e seleção de localidades.
- UNAPI: descoberta de serviços e operações DNS/TCP suportadas pela implementação.
- HTTP: montagem da requisição, recepção de cabeçalhos e corpo, limites de tamanho e timeouts.
- PARSER: extração apenas dos campos necessários da resposta JSON.
- LOCATION: validação e armazenamento do nome, país, coordenadas e fuso.
- WEATHER: conversão do código WMO para descrição e ícone.
- CLOCK: horário local, oito fusos e calendário.
- CACHE: última localização e últimos dados válidos.

Considere a memória limitada do MSX. Prefira buffers fixos com limites conhecidos, parsing incremental e estruturas pequenas. Não carregue bibliotecas ou respostas completas desnecessárias.

LAYOUT DA SCREEN 7

Desenhar diretamente em 512 × 212 pixels. A arte precisa respeitar a resolução nativa e a paleta de 16 cores; não usar antialiasing, transparências graduais ou fontes modernas suavizadas.

Organização:
- Fundo escuro uniforme.
- Moldura externa fina e discreta.
- Faixa superior com o nome do painel à esquerda e horário/data local à direita.
- Quatro painéis retangulares, com cabeçalhos em azul:
  1. WEATHER: ícone grande, localidade, temperatura, condição, máxima/mínima e atualização.
  2. TIME / CLOCK: oito cidades em uma grade compacta de 4 colunas × 2 linhas.
  3. CALENDAR: mês atual, dias da semana e destaque do dia local atual.
  4. LOCATION / NETWORK: CEP/ZIP, país, estado da PICO+ Wi-Fi/UNAPI e resultado da última atualização.
- Rodapé com comandos de teclado curtos.
- Usar separadores simples e alinhamento consistente. Evitar excesso de bordas internas.
- Não desenhar informações de exemplo como se fossem dados reais. O mockup deve usar traços ou campos vazios, como “--°C”, até a consulta retornar dados.
- Manter os textos legíveis em uma captura nativa de 512 × 212.

PALETA

Usar exatamente até 16 índices de cor. Priorizar uma paleta MSX2 legível:
- índice 0: preto para fundo de dados.
- índice 1: cinza escuro para fundo geral.
- índices 2–4: azuis escuros para cabeçalhos e divisórias.
- índices 5–8: roxo ou magenta moderado para acentos.
- índices 9–10: amarelo/laranja para sol e alertas.
- índices 11–13: verdes e cianos para estado da rede e chuva.
- índice 14: cinza claro.
- índice 15: branco para texto de maior prioridade.

As cores finais devem ser ajustadas à paleta efetiva do MSX2 e não depender de tons intermediários inexistentes. Garantir contraste entre texto e fundo.

ICONOGRAFIA METEOROLÓGICA

Criar uma biblioteca de ícones pixel art reutilizáveis, todos com grade nativa de 32 × 32 pixels e desenho simétrico quando aplicável. Implementar cada forma com pixels, retângulos e linhas inteiras; não usar fontes de emoji, imagens externas ou antialiasing.

Padrões primitivos:
- SOL: disco de 10 × 10 pixels, centrado, com oito raios de 4 pixels. Usar amarelo/laranja.
- NUVEM: combinar três volumes arredondados feitos com círculos pixelados e uma base retangular curta. Usar ciano claro.
- GOTAS: três traços diagonais de 2 × 5 pixels, espaçados uniformemente. Usar azul/ciano.
- RAIO: polígono em zigue-zague de 6 a 8 pixels de largura e 12 pixels de altura. Usar amarelo.
- NEVE: flocos formados por três eixos cruzados, cada um com 5 pixels. Usar branco ou ciano claro.
- NEBLINA: três linhas horizontais de 12 a 18 pixels, alternando o início e o fim. Usar cinza claro.
- GRANIZO: nuvem com duas ou três partículas quadradas abaixo. Usar ciano claro e branco.

Ícones compostos:
- Céu limpo: SOL.
- Predominantemente limpo: SOL pequeno parcialmente coberto por NUVEM.
- Parcialmente nublado: SOL atrás de NUVEM.
- Nublado: NUVEM isolada.
- Neblina: NEBLINA; opcionalmente uma pequena NUVEM acima.
- Chuvisco: NUVEM com duas GOTAS curtas.
- Chuva: NUVEM com três GOTAS.
- Pancadas de chuva: NUVEM com três GOTAS inclinadas e espaçadas.
- Neve: NUVEM com três flocos NEVE.
- Pancadas de neve: NUVEM com dois flocos NEVE.
- Trovoada: NUVEM com RAIO; acrescentar GOTAS quando houver chuva.
- Trovoada com granizo: NUVEM, RAIO e GRANIZO, simplificados para caber nos 32 × 32 pixels.

Mapeamento inicial dos códigos WMO:
- 0: céu limpo.
- 1: predominantemente limpo.
- 2: parcialmente nublado.
- 3: nublado.
- 45 e 48: neblina.
- 51–57: chuvisco.
- 61–67 e 80–82: chuva ou pancadas de chuva.
- 71–77 e 85–86: neve ou pancadas de neve.
- 95: trovoada.
- 96 e 99: trovoada com granizo.
- Qualquer código desconhecido: ícone NUVEM com “?” ao lado; nunca falhar por causa de um código não mapeado.

Para cada ícone, definir uma função de desenho independente:
draw_sun(x, y)
draw_cloud(x, y)
draw_rain(x, y, intensity)
draw_snow(x, y, intensity)
draw_lightning(x, y)
draw_fog(x, y)
draw_weather_icon(code, x, y)

As funções devem receber a posição para permitir reutilização. Não desenhar fora da área reservada ao ícone. A intensidade pode alterar a quantidade de gotas ou flocos, sem criar novas cores ou detalhes minúsculos.

ENTREGA E VERIFICAÇÃO

- Salvar o mockup fonte como PNG indexado de 4 bits, 512 × 212.
- Salvar também BMP indexado de 4 bits se a ferramenta de conversão escolhida aceitar esse formato.
- Manter uma versão ampliada para inspeção visual usando vizinho mais próximo, claramente identificada como prévia, nunca como imagem nativa para conversão.
- Se o usuário solicitar um arquivo SC5, usar uma ferramenta de conversão compatível com SCREEN 7 e identificar corretamente o formato produzido. Não renomear PNG/BMP para SC5.
- Conferir a imagem no tamanho nativo: dimensões, paleta, textos, alinhamento, ícones, cortes nas bordas e ausência de pixels fora dos painéis.
- Testar a interface sem rede e com respostas inválidas, além do caminho normal de atualização.
- Documentar a dependência da implementação TCP/IP UNAPI presente na PICO+ e qualquer limitação de HTTPS/TLS.

Github da UNAPI: https://github.com/ducasp/MSX-Development


SETUP do OpenMSX: Documents\openMSX\setups\CIEL (Ademir Carchano) Expert Turbo.oms.

PAPEL

Você é um engenheiro de software sênior especializado em computadores MSX/MSX2/MSX2+/TurboR, e em programação em C para Z80, nos VDPs Yamaha V9938 e V9958, MSX-DOS2 e Assembly Z80 para MSX. Crie uma versão compilada em C do visualizador estilo DASHBOARD.
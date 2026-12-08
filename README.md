# WaterIA — protótipo de monitoramento

Painel local para visualizar o nível de um reservatório de bancada, receber medições do ESP32, guardar histórico em SQLite e sinalizar quedas anormais. Feito para demonstração acadêmica; não é equipamento certificado nem confirma sozinho um vazamento.

## O que está incluído

- Painel responsivo com nível, porcentagem, litros estimados, distância, status de conexão e série temporal.
- API HTTP que recebe medições, converte distância em nível usando a calibração e armazena leituras e alertas em SQLite.
- Detecção híbrida: Isolation Forest não supervisionado sobre nível e variação entre medições; durante o aquecimento, uma regra configurável de queda rápida mantém a demonstração funcional.
- Tela para calibrar distância de vazio/cheio, altura útil, capacidade e limite de queda.
- Controles de cenário no painel e um simulador CLI para gerar dados sem o sensor.
- Exemplo de firmware ESP32/JSN-SR04T enviando HTTP.

## Executar no Windows

Abra o PowerShell nesta pasta:

```powershell
py --version  # use Python 3.10 ou mais recente
py -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install -r requirements.txt
python app.py
```

Abra [http://127.0.0.1:5000](http://127.0.0.1:5000). O banco é criado automaticamente em `data/wateria.db`.

Para abrir no celular conectado à mesma rede Wi-Fi, descubra o IPv4 do computador com `ipconfig` e acesse `http://IP-DO-COMPUTADOR:5000`. O firewall do computador precisa permitir a conexão na rede privada.

## Demonstração sem hardware

Use os botões **Vazio**, **Metade** e **Nível alto** no painel. Em seguida, clique em **Simular queda rápida** para gerar uma sequência de medições descendentes e visualizar o alerta. Outra opção é executar em um segundo terminal:

```powershell
python simulador.py
```

O simulador CLI envia uma leitura a cada 2 segundos. Interrompa com `Ctrl+C`.

## Integração do ESP32

Edite `esp32_wateria.ino` e configure `WIFI_SSID`, `WIFI_PASSWORD` e `API_URL`. `API_URL` deve usar o IPv4 do computador na mesma rede, por exemplo `http://192.168.1.100:5000/api/readings`; `localhost` no ESP32 aponta para o próprio ESP32. Carregue o sketch pelo Arduino IDE com suporte à placa ESP32.

O firmware transmite JSON como:

```json
{"distance_cm": 13.42, "device_id": "wateria-esp32", "source": "esp32"}
```

O backend responde com distância recebida, altura estimada, porcentagem e volume aproximado.

## Como o detector funciona

O Isolation Forest é treinado novamente nas até 80 leituras anteriores quando há pelo menos 20 pontos disponíveis. Ele recebe duas características: nível percentual e queda entre amostras consecutivas. A leitura atual é pontuada pelo modelo; valores isolados frente ao histórico geram alerta com o método e a pontuação registrados. O limite de contaminação inicial é 8% e o modelo usa `random_state=42` para resultados reproduzíveis.

Com menos de 20 leituras, o painel usa a regra configurada de queda mínima em até 30 segundos. Isso não é treinamento supervisionado e não deve ser apresentado como prova de vazamento: uma retirada deliberada também reduz o nível. Sem sensor de fluxo, o sistema detecta comportamento atípico do nível, não a causa.

Para calibração, meça a distância do sensor à superfície com o recipiente vazio e cheio. O cálculo de porcentagem é `100 × (distância_vazia − distância_atual) / (distância_vazia − distância_cheio)`, limitado a 0–100%. Altura e litros são estimativas lineares, adequadas a um recipiente de seção aproximadamente constante. Os valores iniciais (42 cm vazio, 22 cm cheio) são apenas um exemplo para um recipiente de 20 cm de altura; substitua pelas medidas reais. A variante JSN-SR04T-2.0 documenta uma distância mínima de aproximadamente 20 cm, então mantenha a superfície no nível cheio além da zona cega do modelo exato que vocês compraram. Se o recipiente não oferecer essa distância, esse sensor não serve para medir toda a faixa útil da montagem.

## API

| Método | Rota | Uso |
|---|---|---|
| `GET` | `/api/status` | última leitura, estado e alerta não reconhecido |
| `GET` | `/api/readings?limit=120` | histórico para o gráfico |
| `POST` | `/api/readings` | receber leitura do ESP32/simulador |
| `GET` / `PUT` | `/api/settings` | consultar ou salvar calibração |
| `GET` | `/api/alerts` | lista de alertas |
| `POST` | `/api/alerts/<id>/ack` | reconhecer alerta |
| `POST` | `/api/demo/empty`, `/half`, `/high`, `/rapid-drop` | cenários da apresentação |

Este servidor é destinado à rede local de laboratório. Não exponha a porta 5000 diretamente à internet.

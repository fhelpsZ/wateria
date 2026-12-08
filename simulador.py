"""Envia leituras sintéticas contínuas para a API WaterIA."""
import argparse
import json
import random
import time
from urllib.error import URLError
from urllib.request import Request, urlopen


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--url", default="http://127.0.0.1:5000", help="Endereço do backend")
    parser.add_argument("--interval", type=float, default=2.0, help="Intervalo entre leituras, em segundos")
    args = parser.parse_args()
    base_url = args.url.rstrip('/')
    try:
        with urlopen(f"{base_url}/api/settings", timeout=5) as response:
            settings = json.loads(response.read())
    except (URLError, TimeoutError) as error:
        raise SystemExit(f"Não foi possível acessar o backend: {error}")
    level = 72.0
    print(f"Simulador enviando para {base_url}/api/readings; Ctrl+C para parar")
    while True:
        level = max(8.0, min(92.0, level + random.uniform(-1.2, 1.2)))
        distance = settings['empty_distance_cm'] - (settings['empty_distance_cm'] - settings['full_distance_cm']) * level / 100.0
        body = json.dumps({"distance_cm": round(distance, 2), "device_id": "simulador-cli", "source": "simulator"}).encode()
        request = Request(f"{base_url}/api/readings", data=body, headers={"Content-Type": "application/json"}, method="POST")
        try:
            with urlopen(request, timeout=5) as response:
                reading = json.loads(response.read())
            print(f"Nível {reading['level_pct']:5.1f}% | distância {reading['distance_cm']:5.1f} cm")
        except (URLError, TimeoutError) as error:
            print(f"Backend indisponível: {error}")
        time.sleep(max(0.3, args.interval))


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nSimulador encerrado.")

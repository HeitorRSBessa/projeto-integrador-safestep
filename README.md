# SafeStep — Detector de Queda Vestível (ESP32 + MPU6050)

Projeto Integrador de Engenharia Elétrica: dispositivo vestível que detecta quedas em 3 estágios (queda livre, impacto e imobilidade/inclinação horizontal), dispara pré-alarme local com cancelamento e exibe um **Dashboard Web mobile-first** embarcado no próprio ESP32.

---

## 1. Estrutura dos Arquivos

- `detector_queda_esp32/detector_queda_esp32.ino` — Firmware completo do ESP32 (sem bibliotecas externas além das nativas do ESP32).
- `detector_queda_esp32/dashboard_html.h` — Interface web mobile-first servida pelo ESP32 em `PROGMEM`.
- `preview-dashboard.html` — Preview interativo para abrir direto no navegador do PC e testar/editar o visual sem precisar do ESP32 conectado.

---

## 2. Ligações na Protoboard (ESP32 DevKit)

| Componente | Pino no ESP32 | Observação |
|---|---|---|
| **MPU6050 VCC / GND** | `3.3V` / `GND` | Nunca ligar em 5V se o módulo não tiver regulador |
| **MPU6050 SDA** | `GPIO 21` | Barramento I2C |
| **MPU6050 SCL** | `GPIO 22` | Barramento I2C |
| **Buzzer ativo 5V** | `GPIO 25` e `GND` | Positivo (`+`) no GPIO 25, negativo no GND |
| **Motor de vibração** | `GPIO 26` | GPIO 26 -> resistor 1kΩ -> Base do BC547/2N2222; Emissor no GND; Coletor -> Motor -> 3.3V/5V (com diodo 1N4148 em antiparalelo no motor) |
| **LED Verde (Ativo)** | `GPIO 27` | Em série com resistor de 220Ω para o GND |
| **LED Vermelho (Alerta)** | `GPIO 14` | Em série com resistor de 220Ω para o GND |
| **Botão "Estou bem" / Reset** | `GPIO 32` | Outro terminal no `GND` (usa `INPUT_PULLUP` interno) |
| **Botão de Pânico** | `GPIO 33` | Outro terminal no `GND` (usa `INPUT_PULLUP` interno) |

---

## 3. Como Subir o Código na Arduino IDE

1. Abra `detector_queda_esp32/detector_queda_esp32.ino` na **Arduino IDE**.
2. Verifique se o pacote de placas **esp32 by Espressif Systems** está instalado em *Ferramentas -> Placa -> Gerenciador de Placas*.
3. Selecione a placa **ESP32 Dev Module** e a porta **COM** correta.
4. Clique em **Carregar (Upload)** (nenhuma biblioteca extra de MPU6050 precisa ser instalada, pois a comunicação I2C em escala ±8g foi escrita diretamente via `Wire.h`).
5. Abra o **Monitor Serial** em `115200 baud` para conferir se o MPU6050 foi detectado (`[OK] MPU6050 inicializado em +-8g`).

---

## 4. Como Usar o Dashboard no Celular (Apresentação)

1. Ligue o ESP32. Ele cria automaticamente a rede Wi-Fi:
   - **Rede (SSID):** `DetectorQueda-ESP32`
   - **Senha:** `12345678`
2. Conecte o celular nessa rede Wi-Fi (não precisa de internet!).
3. Abra o navegador do celular e acesse: **`http://192.168.4.1`**
4. Fixe o protótipo na posição vertical ("em pé") e clique em **Calibrar Vertical**.
5. Opcional: toque em **Som no Celular: ON** para o celular do "cuidador" apitar junto quando entrar em emergência.
6. Use **Ajustar Limiares** direto no celular durante os testes sobre o colchão para calibrar queda livre, impacto e ângulo sem precisar recompilar o código.

---

## 5. Checklist Rápido de Testes para o Relatório

- [ ] 10 repetições de atividades normais (andar, sentar rápido, agachar, deitar devagar) -> medir **Especificidade**.
- [ ] 10 repetições de quedas simuladas sobre colchão (frente, trás, lateral) -> medir **Sensibilidade**.
- [ ] Testar botão "Estou bem" durante os 10s de pré-alarme.
- [ ] Testar botão de pânico e reset (segurando 3s no botão físico ou pelo dashboard).

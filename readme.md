# 🧪 Estação Compacta Automatizada de Dosagem, Homogeneização e Análise de Líquidos (ESP32)

> **Projeto Aberto e Modular (Open Hardware & Open Source)** desenvolvido no âmbito das atividades de Extensão Acadêmica do curso de **Microeletrônica da Fatec-SP** (2º semestre/2026), integrando as disciplinas de **Química II** e **TQC (Tecnologia Química / Análise por Injeção em Fluxo — FIA)**.

---

## 📖 Visão Geral e Motivação

O ensino de ciências exatas e engenharia enfrenta o desafio de tornar conceitos abstratos — como cinética química, estequiometria, mecânica de fluidos e instrumentação analítica — tangíveis e atraentes para estudantes do Ensino Médio, ensino técnico e entusiastas da cultura *maker*.

Esta estação portátil de bancada foi projetada para substituir agitadores mecânicos convencionais por um **sistema de recirculação hidráulica em circuito fechado com retorno tangencial submerso**. Essa arquitetura evita contaminação cruzada e elimina a formação de bolhas de ar que prejudicam leituras ópticas ou eletroquímicas, permitindo que qualquer estudante, professor ou instituição reproduza o equipamento com componentes acessíveis.

---

## ⚙️ Arquitetura do Sistema

* **Controle Centralizado:** Operado integralmente por um único **ESP32 DevKit V1**, dispensando conversores de nível lógico ($3,3\text{ V} / 5\text{ V}$) e aproveitando os canais nativos de PWM (LEDC) e Wi-Fi integrado.
* **Hidráulica de 3 Canais:**
  * **Canal A e Canal B:** Dosagem independente de reagentes via microbombas de diafragma.
  * **Canal de Recirculação:** Sucção no fundo do béquer e retorno lateral submerso para homogeneização rápida e sem bolhas.
* **Isolamento de Alimentação:** Barramento de potência de $12\text{ V DC}$ para os motores separado do barramento lógico de $5,00\text{ V DC}$ via regulador *step-down* LM2596, com malha GND comum.
* **Operação Offline via Smartphone:** Servidor HTTP embarcado em modo *Access Point* (AP), dispensando roteadores ou acesso à internet em sala de aula ou laboratório.

---

## 🛠️ Lista de Materiais (BOM)

| Qtd. | Componente | Especificação Técnica |
| :---: | :--- | :--- |
| **1x** | Microcontrolador | ESP32 DevKit V1 (30 pinos) |
| **3x** | Microbombas | Modelo Mini 370 ($12\text{ V DC}$) |
| **2x** | Drivers de Motor | Ponte H dupla (TB6612FNG ou L298N) |
| **1x** | Fonte de Alimentação | Fonte chaveada $12\text{ V DC} / 3\text{ A}$ |
| **1x** | Regulador de Tensão | Conversor *step-down* LM2596 (ajustado em **$5,00\text{ V}$**) |
| **2 m** | Tubulação Hidráulica | Mangueira de silicone flexível ($3\text{–}4\text{ mm}$) |
| **1x** | Reator / Vaso de Mistura | Béquer graduado ($50\text{–}100\text{ mL}$) |
| **2x** | Reservatórios | Frascos com tampa para reagentes A e B |
| **1x** | Prototipagem e Interface | Protoboard, jumpers e chave táctil (botão físico) |

> ⚠️ **Alerta de Segurança Elétrica:** Antes de conectar o ESP32, ajuste o potenciômetro do módulo **LM2596** com auxílio de um multímetro até obter exatamente **$5,00\text{ V}$** na saída, garantindo também a interligação do terra (GND) entre a fonte de $12\text{ V}$ e o microcontrolador.

---

## 🔌 Mapeamento de Pinos (Pinout) e Expansão Modular

* **Pinos de Controle Ativos (Drivers & Interface):** `GPIO 25`, `GPIO 26`, `GPIO 27`, `GPIO 14`, `GPIO 32`, `GPIO 33` e `GPIO 4`.
* **Expansão Analógica (Sensores Modulares):** Os conversores analógico-digitais **`GPIO 34`** e **`GPIO 35`** permanecem livres na arquitetura base para o acoplamento futuro de sensores de **pH, turbidez, temperatura ou condutividade**.

---

## 💻 Firmware e Interface Web (`estacao_analise_esp32.ino`)

Desenvolvido em **C/C++ (Arduino IDE — ESP32 Core v3.x)** com arquitetura não-bloqueante:

* **Máquina de Estados Assíncrona (`millis()`):** Executa sequencialmente as 4 etapas do ensaio sem travar a interface de rede ou a leitura de botões:
  1. **Dosagem A** (tempo configurável)
  2. **Pausa de estabilização** ($0,5\text{ s}$)
  3. **Dosagem B** (tempo configurável)
  4. **Homogeneização por recirculação** ($15,0\text{ s}$)
* **Controle de Vazão por PWM (LEDC):** Frequência de **$1\text{ kHz}$** com resolução de **8 bits ($0\text{–}255$)** para ajuste proporcional de velocidade das bombas Mini 370.
* **Rotinas de Escorva e Calibração:** Pulsos dedicados de escorva (*priming* de $5,0\text{ s}$) e de calibração volumétrica/gravimétrica ($10,0\text{ s}$) para determinação da vazão específica ($Q = V / \Delta t$ em $\text{mL/s}$).
* **Segurança:** Tratamento de *debounce* no botão físico e rotina de parada imediata de emergência.

### 🚀 Como Acessar a Interface de Controle
1. Alimente a estação e conecte-se à rede Wi-Fi gerada pelo ESP32:
   * **SSID:** `Estacao_Analise_ESP32`
2. Abra o navegador do celular ou computador e acesse:
   * **Endereço IP:** `http://192.168.4.1`

---

## 📂 Estrutura Sugerida do Repositório

```text
├── firmware/
│   └── estacao_analise_esp32.ino    # Código-fonte principal (C/C++ para ESP32)
├── docs/
│   └── Guia_de_Montagem.pdf         # Manual ilustrado de montagem e calibração
├── hardware/
│   ├── diagrama_eletrico.png        # Esquema de interligação (Pinout e barramentos)
│   └── modelos_3d/                  # Arquivos STL para impactadores e suportes
└── README.md
```

---

## 🗺️ Roadmap do Projeto

* [x] **2026.2 (Concluído):** Concepção da arquitetura aberta, especificação da BOM, desenvolvimento do firmware `estacao_analise_esp32.ino`, guia ilustrado de montagem em PDF e material audiovisual de divulgação STEM.
* [ ] **2027.1 (Em andamento — Disciplinas MCP e TFC):** Desenvolvimento e integração de módulos de sensores analíticos (pH, turbidez e condutividade), impactadores impressos em 3D e acompanhamento técnico da comunidade na replicação do kit.

---

## 🎓 Créditos Acadêmicos

* **Instituição:** Faculdade de Tecnologia de São Paulo (**Fatec-SP**) — Curso de Microeletrônica
* **Coordenação do Curso:** Profª Dra. Ana Neilde Rodrigues da Silva
* **Orientação e Responsáveis Técnicos:** Profª Dra. Maria Lúcia Pereira da Silva e Prof. Me. Gabriel Filgueira
* **Título do Projeto de Extensão:** *Ensino de Físico-Química: Uso de Micro e Mini Reatores para Compreensão de Cinética Química e Mecânica de Fluidos*

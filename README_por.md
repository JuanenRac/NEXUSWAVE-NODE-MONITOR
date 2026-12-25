<!-- =============================================================================
NEXUSWAVE-NODE-MONITOR
Copyright (C) JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/NEXUSWAVE_BANNER.svg" alt="NEXUSWAVE-NODE-MONITOR banner" width="100%">
</p>

# NEXUSWAVE-NODE-MONITOR

<p align="center">
  <a href="README.md">English</a> |
  <a href="README_spa.md">Español</a> |
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <b>Português</b>
</p>

### Monitor e analisador de áudio, MPX e RDS

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.6-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-94a3b8.svg" alt="Maturity">
</p>

---

**Ponto da situação:** versão 0.0.6. Por agora, há umas primeiras peças que funcionam, experimentadas apenas com testes automáticos num PC; as restantes funções descritas abaixo estão previstas. Nada foi experimentado em hardware real.

| | |
|---|---|
| Testes | 17 (`ctest`, `unittest`) |

## Resumo

O NEXUSWAVE é uma plataforma modular de nós, subsistemas e ferramentas para gerar, processar, distribuir, supervisionar e controlar a radiodifusão FM analógica. Trabalha com MPX em banda base; não gera nem amplifica RF.

Uma unidade independente que mede e regista áudio, MPX, RDS e FM desmodulada, distinguindo o medido, o calculado e o estimado. O conversor e o recetor não estão escolhidos. Hoje tem, experimentado apenas com testes no PC: limites de alarme de nível, piloto, RDS e desvio de frequência e deteção de silêncio lidos de ficheiros de definições, estatísticas de um período, a mensagem de telemetria audio.mpx.status e um nó simulado que a mostra. Um analisador de amostras MPX (desvio, níveis de piloto, RDS e áudio), um descodificador RDS e o programa de PC mpx_monitor foram experimentados apenas com sinais simulados. O firmware não analisa nenhuma entrada e nunca se mediu um sinal recebido. Para a placa Waveshare ESP32-P4-ETH o seu firmware tem ainda a rede, as definições pela porta série e as atualizações assinadas (de um pacote ou do GitHub, ambas desligadas por predefinição); não foi executado na placa. No chip pode dar leituras SIMULADAS (nível de áudio, desvio de pico, injeção de piloto e de RDS, silêncio), desligadas em cada arranque e ligadas pela porta série; são avaliadas com os limites, levantam alarmes por MQTT, aparecem no painel web e, se houver um período definido, são publicadas, sempre marcadas como simuladas. O administrador com sessão pode também ligar e desligar essa simulação no painel web. O painel web do nó agrupa as definições por áreas (nó e rede, painel e atualizações e, quando o nó as tem, áudio na rede e potência do transmissor), com nomes em oito línguas e uma lista para tudo o que se liga ou desliga; experimentado num PC, não numa placa.

## Estado do projeto

🟢 Feito e verificado · 🟡 Funciona, com limites conhecidos · 🟠 Feito em parte ou por verificar · 🔴 Por fazer

| Área | Estado | O que significa aqui |
|---|---|---|
| Software | 🟠 | Escrito em parte: existem as primeiras peças; as restantes funções previstas não estão escritas. |
| Testes | 🟠 | Testes automáticos num PC com dados inventados; sem equipamento real. |
| Hardware | 🔴 | Nada correu em hardware real. |
| Documentação | 🟠 | Oito README e primeiras notas; crescerá com o código. |

## Âmbito previsto

- Medição de nível e de piloto
- Leitura de RDS e captura de áudio
- Alarmes ao ultrapassar um limite

## Arquitetura

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-NODE-MONITOR - Arquitetura" width="100%">
</p>

Partes principais: Level and pilot measurement, Capture.

## Estrutura do repositório

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-NODE-MONITOR - Estrutura do repositório" width="100%">
</p>

## Primeiros passos

Clone o repositório e execute a verificação e os testes (Python 3.11 ou superior; as restantes ferramentas dependem da linguagem do repositório):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR.git
cd NEXUSWAVE-NODE-MONITOR
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Regras básicas

- Nada aqui está validado em hardware real; os resultados vêm de documentos, testes ou simuladores.
- As proteções críticas são físicas ou de um controlador independente; nenhuma função ou comando as anula e cada nó mantém autonomia local.
- Na bancada, use carga fictícia ou nenhum andar de RF e cumpra a lei do seu país.

## Repositórios relacionados

**NEXUSWAVE** é composto por repositórios independentes. Cada um tem a sua versão, os seus testes e o seu README; esta é a família completa:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentação, marca e gerador de README do NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Contratos, modelos e esquemas partilhados do NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Contrato HTTP, WebSocket e MQTT com versão do NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Bibliotecas cliente da API do NEXUSWAVE
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simuladores, vetores de conformidade e bancadas do NEXUSWAVE
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - Algoritmos DSP reutilizáveis e motores MPX e RDS
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Software embebido comum dos nós NEXUSWAVE
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - Áudio IP para MPX estéreo e RDS
* **[NEXUSWAVE-NODE-RDS](https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS)** - Nó de geração RDS
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Nó de processamento de áudio e redundância de fontes
* **NEXUSWAVE-NODE-MONITOR** (este repositório) - Monitor e analisador de áudio, MPX e RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Telemetria, alarmes e controlo autorizado de transmissores
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - Servidor de API do NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transporte, descoberta e comunicação segura
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Serviço de telemetria e alarmes do servidor
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Componentes web partilhados e regras de design
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Consola web do NEXUSWAVE
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - Ecrã tátil local de operação
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Eletrónica, mecânica e cadeia MPX analógica
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Utilitários de teste, diagnóstico e manutenção
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Instala e atualiza o NEXUSWAVE num computador
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Operação remota e supervisão em Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Operação e supervisão remotas no iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Estado e alarmes num relógio Wear OS

## 👤 Autor

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Licença

GPL-3.0-or-later. Ver [LICENSE](LICENSE). Verifique as licenças do código de terceiros antes de o reutilizar.

/*
  AURORA SENSOR - programa V1.6
  Placa: ESP32-C6-DevKitC-1 | Esquema eletrico: revisao 4.4

  Arduino IDE:
    - Pacote "esp32 by Espressif Systems" (compilado com 3.3.13 e 4.0.0)
    - Placa: ESP32C6 Dev Module
    - Partition Scheme: Minimal SPIFFS (1.9MB APP with OTA)
    - Bibliotecas: ArduinoJson 7, PubSubClient 2.8, DHT sensor library (Adafruit) + Adafruit Unified Sensor

  Primeiro acesso: rede Wi-Fi "Aurora-XXXXXX", senha aurora1234, pagina http://192.168.4.1
                   usuario admin, senha aurora1234 (troque na aba Sistema)
  Resgate: segure o botao BOOT por 5 s com o aparelho ligado. Apaga a rede e volta a senha padrao.

  Grupo: ate 8 sensores trocam alarmes direto por ESP-NOW, sem servidor.
         Todos precisam do mesmo nome e senha de grupo e da mesma rede Wi-Fi (mesmo canal).

  ATENCAO: nao substitui detector de fumaca ou de gas certificado.
*/
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Update.h>
#include <time.h>
#include <math.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <esp_now.h>
#include "mbedtls/md.h"
#include <DHT.h>
#include "pagina.h"

#define VERSAO "V1.6"

// ---------- pinos (esquema rev. 4.4) ----------
const uint8_t PIN_GAS = 6;      // J1-5,  meio do divisor R1/R2 (era GPIO0, J1-7, ate o esquema 4.3)
const uint8_t PIN_DHT = 1;      // J1-8,  DATA do DHT22
const uint8_t PIN_BUZ = 2;      // J1-12, R4 -> base do Q1
const uint8_t PIN_LED = 3;      // J1-13, R7 -> LED1
const uint8_t PIN_BOOT = 9;     // botao BOOT da placa

const float DIVISOR = (20.0f + 10.0f) / 10.0f;   // R1 = 20k, R2 = 10k (esquema rev. 4.4). Mude se usar outros valores
const float VCC_GAS = 5.0f;
const uint32_t AQUECE_MS = 180000UL;   // MQ-135: alarme so vale depois disso
const uint32_t LEITURA_MS = 2500UL;
const uint32_t TESTE_MS = 5000UL;
const char *SENHA_PADRAO = "aurora1234";

// ---------- configuracao ----------
struct CfgSensor { bool on, alarme; float ganho, offset, min, max; };
struct CfgLed { uint32_t on, off; };
enum { TEMP, UMID, GAS, NS };
struct CfgCtrl {                       // so numeros: copiada pela tarefa de controle
  CfgSensor s[NS];
  float r0;                            // resistencia relativa do MQ-135 em ar limpo (0 = sem calibrar)
  bool buzOn, buzAtivo; uint32_t buzFreq;    // buzAtivo: buzzer com oscilador proprio (so liga/desliga)
  CfgLed ledOk, ledErro, ledAlarme;
  bool sireneRemota;                   // toca a sirene com alarme de outro sensor do grupo
  bool rgb;                            // LED RGB da placa (GPIO8), para diagnostico com a tampa aberta
};
struct Cfg {
  CfgCtrl c;
  String nome;
  String ssid, wsenha; bool dhcp; String ip, masc, gw, dns;
  bool mqttOn, tls; String host, muser, msenha, topico, topicoTodos; uint16_t porta; uint32_t intervalo;
  String senha;                        // senha da pagina e da rede propria do aparelho
  bool grupoOn; String grupoNome, grupoSenha;
};
Cfg cfg;                               // usada so no loop(); cfg.c e protegida por trava
String caPem;

const char *CHAVE[NS] = {"temp", "umid", "gas"};
const char *TITULO[NS] = {"Temperatura", "Umidade", "Gás"};
const float HIST[NS] = {0.5f, 2.0f, 5.0f};    // histerese dos alarmes

// ---------- estado ----------
struct Estado {
  float bruto[NS], valor[NS];
  bool ok[NS], al[NS];
  float vAO, r;                        // tensao do MQ-135 e resistencia relativa atual
  bool aquecendo, silenciado, teste, lido;
  bool remoto, erroGrupo;              // alarme vindo de outro sensor / sensor do grupo sem contato
} est;
bool erroRede = true;                  // Wi-Fi ou MQTT com problema (escrito pelo loop)
bool pedeSilencio = false;
uint32_t testeAte = 0, testeGrupoAte = 0;
bool buzAtivoBoot = true;              // tipo de buzzer na partida (trocar o tipo reinicia o aparelho)
uint32_t sireneOffAte = 0;             // sirene desabilitada por comando ate este millis() (0 = habilitada)
String sireneOrigem;                   // quem desabilitou: servidor, grupo ou local
SemaphoreHandle_t trava;
#define TRAVA() xSemaphoreTake(trava, portMAX_DELAY)
#define SOLTA() xSemaphoreGive(trava)

// ---------- grupo ESP-NOW (tipos ficam aqui no topo: o Arduino IDE cria os
// prototipos das funcoes antes da primeira funcao, e eles usam estes tipos) ----------
const uint8_t BCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
const int MAX_PARES = 8;
const uint32_t ONLINE_MS = 8000, SUMIDO_MS = 30000;
enum { MSG_ESTADO = 1, MSG_SILENCIO = 2, MSG_COMANDO = 3 };
enum { CMD_DESABILITA = 2, CMD_HABILITA = 3 };
enum { F_TESTE_GRUPO = 1, F_ERRO = 2 };
struct __attribute__((packed)) MsgNow {
  char magic[4];                       // "AUR1"
  uint8_t tipo, flags, mapa, rsv;
  uint32_t grupo, boot, seq;
  int16_t v[NS];                       // x10; INT16_MIN = sem leitura
  char nome[24];
  uint8_t assinatura[16];
};
struct Par {
  bool usado; uint8_t mac[6]; char nome[25];
  uint32_t boot, seq, visto;           // visto = millis() da ultima mensagem valida (0 = nunca)
  uint8_t mapa, flags; int16_t v[NS];
};
Par pares[MAX_PARES];
// Avisos avulsos ao grupo. Broadcast nao tem confirmacao: cada aviso sai REPETE vezes.
// So a tarefa de controle transmite, entao o alarme nao espera a rede nem o MQTT.
const uint8_t REPETE = 4;
struct Aviso { uint8_t tipo, cmd, vezes; uint32_t arg; };
Aviso avSilencio = {0, 0, 0, 0}, avComando = {0, 0, 0, 0};   // protegidos pela trava

// Marca de tempo para guardar: 0 significa "nunca", entao so o instante 0 e trocado por 1.
// (Usar "millis() | 1" podia marcar 1 ms no futuro, e "agora - marca" virava um numero enorme.)
uint32_t marca() { uint32_t t = millis(); return t ? t : 1; }
uint32_t ligadoHa() {                  // segundos desde que ligou; so o loop chama. Nao zera aos 49 dias
  static uint32_t antes = 0, voltas = 0; uint32_t t = millis();
  if (t < antes) voltas++;
  antes = t; return (uint32_t)((((uint64_t)voltas << 32) | t) / 1000);
}
uint32_t faltaS(uint32_t ate) { int32_t d = ate ? (int32_t)(ate - millis()) : 0; return d > 0 ? d / 1000 : 0; }

String idChip;
DHT dht(PIN_DHT, DHT22);
Preferences prefs;
WebServer web(80);
WiFiClient netSimples;
WiFiClientSecure netTls;
PubSubClient mqtt;
String erroMqtt;
bool apLigado = false;
uint32_t reiniciaEm = 0;

// =====================================================================
//  Configuracao: padrao, leitura, validacao e gravacao
// =====================================================================
void cfgPadrao(Cfg &k) {
  k.c.s[TEMP] = {true, true, 1, 0, 10, 35};
  k.c.s[UMID] = {true, true, 1, 0, 30, 80};
  k.c.s[GAS]  = {true, true, 1, 0, 0, 200};
  k.c.r0 = 0;
  k.c.buzOn = true; k.c.buzAtivo = true; k.c.buzFreq = 2700;
  k.c.ledOk = {100, 2900}; k.c.ledErro = {500, 500}; k.c.ledAlarme = {100, 100};
  k.c.sireneRemota = true; k.c.rgb = true;
  k.grupoOn = false; k.grupoNome = "aurora"; k.grupoSenha = "";
  k.nome = "Aurora Sensor";
  k.ssid = ""; k.wsenha = ""; k.dhcp = true;
  k.ip = ""; k.masc = "255.255.255.0"; k.gw = ""; k.dns = "";
  k.mqttOn = false; k.tls = false; k.host = ""; k.muser = ""; k.msenha = "";
  k.topico = "auroralab/" + idChip; k.topicoTodos = "auroralab/todos/comando"; k.porta = 1883; k.intervalo = 30;
  k.senha = SENHA_PADRAO;
}

bool numOk(float v, float a, float b) { return isfinite(v) && v >= a && v <= b; }
bool ipOk(const String &s) { IPAddress a; return a.fromString(s) && (uint32_t)a != 0; }

// Aplica em k o que vier em j. Devolve "" ou a mensagem de erro.
String aplica(Cfg &k, JsonVariantConst j) {
  if (j["nome"].is<const char *>()) {
    String n = j["nome"].as<String>(); n.trim();
    if (n.length() < 1 || n.length() > 32) return "O nome precisa ter de 1 a 32 caracteres.";
    k.nome = n;
  }
  for (int i = 0; i < NS; i++) {
    JsonVariantConst s = j[CHAVE[i]];
    if (s.isNull()) continue;
    CfgSensor &c = k.c.s[i];
    c.on = s["on"] | c.on; c.alarme = s["alarme"] | c.alarme;
    c.ganho = s["ganho"] | c.ganho; c.offset = s["offset"] | c.offset;
    c.min = s["min"] | c.min; c.max = s["max"] | c.max;
    String t = String(TITULO[i]) + ": ";
    if (!numOk(c.ganho, 0.1, 10)) return t + "o ganho precisa ficar entre 0,1 e 10.";
    if (!numOk(c.offset, -500, 500)) return t + "o ajuste precisa ficar entre -500 e 500.";
    if (!numOk(c.min, -100, 10000) || !numOk(c.max, -100, 10000)) return t + "limite fora da faixa.";
    if (i != GAS && c.min >= c.max) return t + "o limite mínimo precisa ser menor que o máximo.";
  }
  if (!j["r0"].isNull()) { float r = j["r0"] | 0.0f; if (numOk(r, 0, 1e6)) k.c.r0 = r; }
  JsonVariantConst b = j["buzzer"];
  if (!b.isNull()) {
    k.c.buzOn = b["on"] | k.c.buzOn; k.c.buzAtivo = b["ativo"] | k.c.buzAtivo;
    long f = b["freq"] | (long)k.c.buzFreq;
    if (f < 500 || f > 8000) return "A frequência do buzzer precisa ficar entre 500 e 8000 Hz.";
    k.c.buzFreq = f;
  }
  JsonVariantConst l = j["led"];
  if (!l.isNull()) {
    const char *nm[3] = {"ok", "erro", "alarme"};
    CfgLed *p[3] = {&k.c.ledOk, &k.c.ledErro, &k.c.ledAlarme};
    k.c.rgb = l["rgb"] | k.c.rgb;
    for (int i = 0; i < 3; i++) {
      long a = l[nm[i]]["on"] | (long)p[i]->on, d = l[nm[i]]["off"] | (long)p[i]->off;
      if (a < 0 || a > 60000 || d < 0 || d > 60000) return "Os tempos do LED precisam ficar entre 0 e 60000 ms.";
      p[i]->on = a; p[i]->off = d;
    }
  }
  JsonVariantConst r = j["rede"];
  if (!r.isNull()) {
    k.ssid = r["ssid"] | k.ssid; k.dhcp = r["dhcp"] | k.dhcp;
    k.ip = r["ip"] | k.ip; k.masc = r["masc"] | k.masc; k.gw = r["gw"] | k.gw; k.dns = r["dns"] | k.dns;
    if (r["aberta"] | false) k.wsenha = "";
    else { String s = r["senha"] | ""; if (s.length()) k.wsenha = s; }
    if (k.ssid.length() > 32) return "O nome da rede Wi-Fi tem no máximo 32 caracteres.";
    if (k.wsenha.length() && (k.wsenha.length() < 8 || k.wsenha.length() > 63)) return "A senha do Wi-Fi precisa ter de 8 a 63 caracteres.";
    if (!k.dhcp) {
      if (!ipOk(k.ip)) return "IP inválido.";
      if (!ipOk(k.masc)) return "Máscara inválida.";
      if (!ipOk(k.gw)) return "Gateway inválido.";
      if (k.dns.length() && !ipOk(k.dns)) return "DNS inválido.";
      IPAddress a, m, g; a.fromString(k.ip); m.fromString(k.masc); g.fromString(k.gw);
      for (int i = 0; i < 4; i++) if ((a[i] & m[i]) != (g[i] & m[i])) return "O IP e o gateway precisam estar na mesma rede.";
    }
  }
  JsonVariantConst q = j["mqtt"];
  if (!q.isNull()) {
    k.mqttOn = q["on"] | k.mqttOn; k.tls = q["tls"] | k.tls;
    k.host = q["host"] | k.host; k.host.trim();
    k.muser = q["user"] | k.muser; k.topico = q["topico"] | k.topico; k.topico.trim();
    k.topicoTodos = q["topicoTodos"] | k.topicoTodos; k.topicoTodos.trim();
    if (k.topicoTodos.length() > 80 || k.topicoTodos.indexOf('#') >= 0 || k.topicoTodos.indexOf('+') >= 0)
      return "Tópico de comandos para todos inválido: até 80 caracteres, sem # nem +.";
    if (q["semSenha"] | false) k.msenha = "";
    else { String s = q["senha"] | ""; if (s.length()) k.msenha = s; }
    long p = q["porta"] | (long)k.porta, t = q["intervalo"] | (long)k.intervalo;
    if (p < 1 || p > 65535) return "Porta MQTT inválida.";
    if (t < 5 || t > 3600) return "O intervalo de envio precisa ficar entre 5 e 3600 segundos.";
    if (k.host.length() > 100 || k.muser.length() > 100 || k.msenha.length() > 200) return "Campo do MQTT longo demais.";
    if (k.mqttOn && !k.host.length()) return "Informe o endereço do servidor MQTT.";
    if (!k.topico.length() || k.topico.length() > 80 || k.topico.indexOf('#') >= 0 || k.topico.indexOf('+') >= 0 || k.topico.startsWith("/") || k.topico.endsWith("/"))
      return "Tópico MQTT inválido: até 80 caracteres, sem # nem + e sem barra nas pontas.";
    k.porta = p; k.intervalo = t;
  }
  JsonVariantConst gr = j["grupo"];
  if (!gr.isNull()) {
    k.grupoOn = gr["on"] | k.grupoOn; k.c.sireneRemota = gr["sirene"] | k.c.sireneRemota;
    k.grupoNome = gr["nome"] | k.grupoNome; k.grupoNome.trim();
    String s = gr["senha"] | ""; if (s.length()) k.grupoSenha = s;
    if (k.grupoNome.length() < 1 || k.grupoNome.length() > 24) return "O nome do grupo precisa ter de 1 a 24 caracteres.";
    if (k.grupoSenha.length() && (k.grupoSenha.length() < 8 || k.grupoSenha.length() > 63)) return "A senha do grupo precisa ter de 8 a 63 caracteres.";
    if (k.grupoOn && !k.grupoSenha.length()) return "Defina a senha do grupo. Ela precisa ser igual nos sensores.";
  }
  if (j["senhaWeb"].is<const char *>()) {
    String s = j["senhaWeb"].as<String>();
    if (s.length()) {
      if (s.length() < 8 || s.length() > 63) return "A senha do aparelho precisa ter de 8 a 63 caracteres.";
      for (size_t i = 0; i < s.length(); i++) if (s[i] < 33 || s[i] > 126) return "Use só letras sem acento, números e símbolos na senha.";
      k.senha = s;
    }
  }
  return "";
}

// segredos = true so para gravar na memoria. Para a pagina, as senhas nunca saem.
void cfgJson(const Cfg &k, JsonDocument &d, bool segredos) {
  d["nome"] = k.nome; d["r0"] = k.c.r0;
  for (int i = 0; i < NS; i++) {
    const CfgSensor &c = k.c.s[i]; JsonObject s = d[CHAVE[i]].to<JsonObject>();
    s["on"] = c.on; s["alarme"] = c.alarme; s["ganho"] = c.ganho; s["offset"] = c.offset; s["min"] = c.min; s["max"] = c.max;
  }
  d["buzzer"]["on"] = k.c.buzOn; d["buzzer"]["ativo"] = k.c.buzAtivo; d["buzzer"]["freq"] = k.c.buzFreq;
  d["led"]["ok"]["on"] = k.c.ledOk.on; d["led"]["ok"]["off"] = k.c.ledOk.off;
  d["led"]["erro"]["on"] = k.c.ledErro.on; d["led"]["erro"]["off"] = k.c.ledErro.off;
  d["led"]["alarme"]["on"] = k.c.ledAlarme.on; d["led"]["alarme"]["off"] = k.c.ledAlarme.off;
  d["led"]["rgb"] = k.c.rgb;
  JsonObject r = d["rede"].to<JsonObject>();
  r["ssid"] = k.ssid; r["dhcp"] = k.dhcp; r["ip"] = k.ip; r["masc"] = k.masc; r["gw"] = k.gw; r["dns"] = k.dns;
  JsonObject q = d["mqtt"].to<JsonObject>();
  q["on"] = k.mqttOn; q["tls"] = k.tls; q["host"] = k.host; q["porta"] = k.porta; q["user"] = k.muser; q["topico"] = k.topico; q["topicoTodos"] = k.topicoTodos; q["intervalo"] = k.intervalo;
  JsonObject gr = d["grupo"].to<JsonObject>();
  gr["on"] = k.grupoOn; gr["nome"] = k.grupoNome; gr["sirene"] = k.c.sireneRemota;
  if (segredos) { r["senha"] = k.wsenha; q["senha"] = k.msenha; d["senhaWeb"] = k.senha; gr["senha"] = k.grupoSenha; }
  else { r["temSenha"] = k.wsenha.length() > 0; q["temSenha"] = k.msenha.length() > 0; q["temCa"] = caPem.length() > 0; gr["temSenha"] = k.grupoSenha.length() > 0; }
}

bool grava() {
  JsonDocument d; cfgJson(cfg, d, true);
  String s; serializeJson(d, s);
  return prefs.putString("cfg", s) == s.length();
}

void carrega() {
  cfgPadrao(cfg);
  caPem = prefs.getString("ca", "");
  String s = prefs.getString("cfg", "");
  if (!s.length()) return;
  JsonDocument d;
  if (deserializeJson(d, s)) { Serial.println("Configuracao ilegivel, usando a padrao"); return; }
  Cfg n = cfg;
  String e = aplica(n, d.as<JsonVariantConst>());
  if (e.length()) Serial.println("Configuracao recusada: " + e); else cfg = n;
}

// =====================================================================
//  Grupo ESP-NOW
//  Cada sensor anuncia seu estado em broadcast: a cada 2 s, ou a cada 0,5 s
//  com alarme ou teste. A mensagem leva uma assinatura HMAC-SHA256 feita com
//  a senha do grupo e um contador que nunca volta, para recusar mensagens
//  falsas ou repetidas. Protecao para uso domestico: o conteudo nao e cifrado.
// =====================================================================

uint8_t chaveGrupo[32], meuMac[6];
uint32_t idGrupo = 0, bootCont = 0, seqNow = 0, canalAp = 1;
bool nowOk = false, paresMudou = false, grupoAtivo = false;
uint32_t nowRecusadas = 0;               // protegido pela trava

String macTexto(const uint8_t *m) { char b[18]; snprintf(b, sizeof b, "%02x:%02x:%02x:%02x:%02x:%02x", m[0], m[1], m[2], m[3], m[4], m[5]); return b; }
bool macDeTexto(const String &s, uint8_t *m) {
  unsigned v[6];
  if (sscanf(s.c_str(), "%x:%x:%x:%x:%x:%x", v, v + 1, v + 2, v + 3, v + 4, v + 5) != 6) return false;
  for (int i = 0; i < 6; i++) { if (v[i] > 255) return false; m[i] = v[i]; }
  return true;
}
void sha256(const String &s, uint8_t *out) {
  mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), (const unsigned char *)s.c_str(), s.length(), out);
}
// chama com a trava presa
void preparaGrupo() {
  uint8_t h[32];
  sha256("aurora-grupo-v1:" + cfg.grupoSenha, chaveGrupo);
  sha256("aurora-id-v1:" + cfg.grupoNome, h);
  memcpy(&idGrupo, h, 4);
  grupoAtivo = cfg.grupoOn && cfg.grupoSenha.length() > 0;
}
// HMAC-SHA256 (RFC 2104) feito a mao: mbedtls_md_hmac nao existe mais no nucleo 4.0
void assina(const uint8_t *mac, const MsgNow &m, uint8_t *out) {
  const size_t n = offsetof(MsgNow, assinatura);
  uint8_t dentro[64 + 6 + sizeof(MsgNow)], fora[64 + 32], h[32];
  const mbedtls_md_info_t *sha = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  for (int i = 0; i < 64; i++) {
    uint8_t k = i < 32 ? chaveGrupo[i] : 0;
    dentro[i] = k ^ 0x36; fora[i] = k ^ 0x5c;
  }
  memcpy(dentro + 64, mac, 6); memcpy(dentro + 70, &m, n);
  mbedtls_md(sha, dentro, 70 + n, fora + 64);
  mbedtls_md(sha, fora, sizeof fora, h);
  memcpy(out, h, 16);
}
bool assinaturaOk(const uint8_t *mac, const MsgNow &m) {
  uint8_t a[16], d = 0; assina(mac, m, a);
  for (int i = 0; i < 16; i++) d |= a[i] ^ m.assinatura[i];   // tempo constante
  return d == 0;
}
void salvaPares() {
  JsonDocument d; JsonArray l = d.to<JsonArray>();
  TRAVA();
  for (auto &p : pares) if (p.usado) { JsonObject o = l.add<JsonObject>(); o["mac"] = macTexto(p.mac); o["nome"] = p.nome; }
  paresMudou = false;
  SOLTA();
  String s; serializeJson(d, s); prefs.putString("pares", s);
}
void carregaPares() {
  JsonDocument d;
  if (deserializeJson(d, prefs.getString("pares", "[]"))) return;
  int i = 0;
  for (JsonObject o : d.as<JsonArray>()) {
    if (i >= MAX_PARES) break;
    Par &p = pares[i]; memset(&p, 0, sizeof p);
    if (!macDeTexto(o["mac"] | "", p.mac)) continue;
    strlcpy(p.nome, o["nome"] | "?", sizeof p.nome);
    for (int k = 0; k < NS; k++) p.v[k] = INT16_MIN;
    p.usado = true; i++;
  }
}

void recebeNow(const esp_now_recv_info_t *info, const uint8_t *dados, int len) {
  if (len != (int)sizeof(MsgNow)) return;
  MsgNow m; memcpy(&m, dados, sizeof m);
  if (memcmp(m.magic, "AUR1", 4) || !memcmp(info->src_addr, meuMac, 6)) return;
  TRAVA();
  if (!grupoAtivo || m.grupo != idGrupo || !assinaturaOk(info->src_addr, m)) { nowRecusadas++; SOLTA(); return; }
  Par *p = nullptr, *livre = nullptr;
  for (auto &q : pares) {
    if (q.usado && !memcmp(q.mac, info->src_addr, 6)) { p = &q; break; }
    if (!q.usado && !livre) livre = &q;
  }
  if (p) {                                     // contador precisa subir: recusa mensagem repetida
    if (m.boot < p->boot || (m.boot == p->boot && m.seq <= p->seq)) { nowRecusadas++; SOLTA(); return; }
  } else {
    if (!livre) { SOLTA(); return; }           // grupo cheio
    p = livre; memset(p, 0, sizeof *p); p->usado = true; memcpy(p->mac, info->src_addr, 6); paresMudou = true;
  }
  p->boot = m.boot; p->seq = m.seq; p->visto = marca();
  char nome[25]; memcpy(nome, m.nome, 24); nome[24] = 0;
  if (strcmp(nome, p->nome)) { strlcpy(p->nome, nome, sizeof p->nome); paresMudou = true; }
  if (m.tipo == MSG_ESTADO) { p->mapa = m.mapa & 7; p->flags = m.flags; memcpy(p->v, m.v, sizeof p->v); }
  else if (m.tipo == MSG_SILENCIO) pedeSilencio = true;
  else if (m.tipo == MSG_COMANDO) {             // comando do servidor repassado por outro sensor
    uint32_t seg = (uint16_t)m.v[0] | ((uint32_t)(uint16_t)m.v[1] << 16);
    if (m.rsv == CMD_DESABILITA && seg >= 6 && seg <= 86400) { if (!sireneOffAte) sireneOrigem = "grupo"; sireneOffAte = (millis() + seg * 1000UL) | 1; }
    else if (m.rsv == CMD_HABILITA) sireneOffAte = 0;
  }
  SOLTA();
}

void enviaNow(uint8_t tipo, uint8_t cmd = 0, uint32_t arg = 0) {
  if (!nowOk) return;
  MsgNow m; memset(&m, 0, sizeof m);
  memcpy(m.magic, "AUR1", 4); m.tipo = tipo;
  TRAVA();
  if (!grupoAtivo) { SOLTA(); return; }
  for (int i = 0; i < NS; i++) {
    if (est.al[i]) m.mapa |= 1 << i;
    if (!est.ok[i]) m.flags |= F_ERRO;
    m.v[i] = isnan(est.valor[i]) ? INT16_MIN : (int16_t)lroundf(constrain(est.valor[i], -3000.0f, 3000.0f) * 10);
  }
  if (testeGrupoAte) m.flags |= F_TESTE_GRUPO;
  if (tipo == MSG_COMANDO) { m.rsv = cmd; m.v[0] = (int16_t)(arg & 0xFFFF); m.v[1] = (int16_t)(arg >> 16); }
  m.grupo = idGrupo; m.boot = bootCont; m.seq = ++seqNow;
  size_t nn = cfg.nome.length();
  if (nn > sizeof m.nome) { nn = sizeof m.nome; while (nn && ((uint8_t)cfg.nome[nn] & 0xC0) == 0x80) nn--; }   // nao corta letra acentuada ao meio
  memcpy(m.nome, cfg.nome.c_str(), nn);
  assina(meuMac, m, m.assinatura);
  SOLTA();
  esp_now_send(BCAST, (const uint8_t *)&m, sizeof m);
}

// chama sem a trava; o envio acontece na tarefa de controle
void avisaGrupo(uint8_t tipo, uint8_t cmd = 0, uint32_t arg = 0) {
  TRAVA();
  if (tipo == MSG_SILENCIO) avSilencio = {tipo, cmd, REPETE, arg}; else avComando = {tipo, cmd, REPETE, arg};
  SOLTA();
}

// roda na tarefa de controle
void transmiteGrupo() {
  static uint32_t tEnvia = 0, tAviso = 0; static uint8_t antes = 255;
  TRAVA();
  uint8_t sinal = 0;
  for (int i = 0; i < NS; i++) if (est.al[i]) sinal |= 1 << i;
  if (testeGrupoAte) sinal |= 0x40;
  bool vai = grupoAtivo && est.lido;
  Aviso a1 = {0, 0, 0, 0}, a2 = {0, 0, 0, 0};
  if (!grupoAtivo) avSilencio.vezes = avComando.vezes = 0;
  else if (millis() - tAviso >= 60 && (avSilencio.vezes || avComando.vezes)) {
    tAviso = millis();
    if (avSilencio.vezes) { a1 = avSilencio; avSilencio.vezes--; }
    if (avComando.vezes) { a2 = avComando; avComando.vezes--; }
  }
  SOLTA();
  if (a1.vezes) enviaNow(a1.tipo, a1.cmd, a1.arg);
  if (a2.vezes) enviaNow(a2.tipo, a2.cmd, a2.arg);
  if (!vai) return;
  if (sinal != antes || millis() - tEnvia >= (sinal ? 500UL : 2000UL)) { antes = sinal; tEnvia = millis(); enviaNow(MSG_ESTADO); }
}

// roda no loop: gravacoes na memoria
void cuidaGrupo() {
  static bool acertou = false;
  if (paresMudou) salvaPares();
  // Com a hora da internet, o contador passa a ser a data. Assim, um aparelho com a
  // memoria zerada volta com um contador maior que o antigo e o grupo o aceita.
  if (!acertou && WiFi.status() == WL_CONNECTED) {
    time_t a = time(nullptr);
    if (a > 1700000000) {
      acertou = true;
      TRAVA(); bool muda = (uint32_t)a > bootCont; if (muda) { bootCont = (uint32_t)a; seqNow = 0; } SOLTA();
      if (muda) prefs.putUInt("boot", (uint32_t)a);
    }
  }
}

// =====================================================================
//  Tarefa de controle: sensores, alarmes, LED e buzzer.
//  Roda separada da rede: o alarme local funciona mesmo sem Wi-Fi.
// =====================================================================
bool avaliaAlarme(int i, const CfgSensor &c, float v, bool antes) {
  float h = antes ? HIST[i] : 0;                 // para sair do alarme, precisa voltar um pouco mais
  if (v > c.max - h) return true;
  return i != GAS && v < c.min + h;
}

void leSensores(const CfgCtrl &c) {
  static uint8_t falhas[NS] = {0}, conta[NS] = {0};
  static bool al[NS] = {false};
  static float rSuave = 0;
  float bruto[NS] = {NAN, NAN, NAN};
  float v = 0;

  if (c.s[TEMP].on || c.s[UMID].on) {
    bruto[UMID] = dht.readHumidity();            // dispara a leitura
    bruto[TEMP] = dht.readTemperature();         // aproveita a mesma leitura
  }
  if (c.s[GAS].on) {
    uint32_t soma = 0;
    for (int i = 0; i < 32; i++) { soma += analogReadMilliVolts(PIN_GAS); delay(1); }
    v = soma / 32.0f / 1000.0f * DIVISOR;
    if (v > 0.02f) {                             // abaixo disso: fio solto ou sensor sem 5 V
      float vv = v < VCC_GAS - 0.02f ? v : VCC_GAS - 0.02f;
      float r = (VCC_GAS - vv) / vv;             // proporcional a resistencia do sensor
      rSuave = rSuave > 0 ? rSuave * 0.7f + r * 0.3f : r;
      if (c.r0 > 0) bruto[GAS] = 100.0f * c.r0 / rSuave;   // 100 = ar limpo da calibracao
    } else rSuave = 0;
  } else rSuave = 0;
  static bool quente = false;                    // trava em true: millis() volta a zero a cada 49 dias
  if (millis() >= AQUECE_MS) quente = true;
  bool aquecendo = !quente;

  TRAVA();
  est.vAO = v; est.r = rSuave; est.aquecendo = aquecendo;
  for (int i = 0; i < NS; i++) {
    const CfgSensor &s = c.s[i];
    bool lido = i == GAS ? rSuave > 0 : !isnan(bruto[i]);
    if (!s.on) { falhas[i] = 0; conta[i] = 0; al[i] = false; est.ok[i] = true; est.al[i] = false; est.bruto[i] = est.valor[i] = NAN; continue; }
    if (lido) falhas[i] = 0; else if (falhas[i] < 255) falhas[i]++;
    est.ok[i] = falhas[i] < 3;                   // erro so depois de 3 falhas seguidas
    if (!isnan(bruto[i])) { est.bruto[i] = bruto[i]; est.valor[i] = bruto[i] * s.ganho + s.offset; }
    else if (!est.ok[i] || (i == GAS && c.r0 <= 0)) est.bruto[i] = est.valor[i] = NAN;
    bool vale = s.alarme && !(i == GAS && (aquecendo || c.r0 <= 0));
    if (!vale) { al[i] = false; conta[i] = 0; }
    else if (!isnan(bruto[i])) {                 // sem leitura nova, mantem o alarme como estava
      bool q = avaliaAlarme(i, s, est.valor[i], al[i]);
      if (q != al[i]) { if (++conta[i] >= 2) { al[i] = q; conta[i] = 0; } } else conta[i] = 0;
    }
    est.al[i] = al[i];
  }
  est.lido = true;
  SOLTA();
}

void tarefaControle(void *) {
  uint32_t tLeitura = millis() - LEITURA_MS + 1500, tLed = millis(), tBoot = 0;
  uint8_t modoAntes = 255; bool ledOn = false, somAntes = false; uint32_t corAntes = 0xFFFFFFFF;
  uint16_t calados = 0;                          // alarmes silenciados: bits 0-2 locais, 3-10 do grupo
  for (;;) {
    TRAVA(); CfgCtrl c = cfg.c; SOLTA();
    if (millis() - tLeitura >= LEITURA_MS) { tLeitura = millis(); leSensores(c); }

    TRAVA();
    uint16_t mapa = 0, remoto = 0; bool erro = erroRede, testeRemoto = false, sumido = false;
    for (int i = 0; i < NS; i++) { if (est.al[i]) mapa |= 1 << i; if (!est.ok[i]) erro = true; }
    uint32_t t = millis();
    if (grupoAtivo) for (int i = 0; i < MAX_PARES; i++) {
      const Par &p = pares[i];
      if (!p.usado) continue;
      bool online = p.visto && t - p.visto < ONLINE_MS;
      if ((!p.visto && t > 60000) || (p.visto && t - p.visto > SUMIDO_MS)) sumido = true;
      // o alarme de um sensor que parou de responder continua valendo ate ser silenciado
      if (p.mapa) remoto |= 1 << (3 + i);
      if (online && (p.flags & F_TESTE_GRUPO)) testeRemoto = true;
    }
    uint16_t total = mapa | remoto;
    if (pedeSilencio) { calados |= total; pedeSilencio = false; testeAte = 0; testeGrupoAte = 0; }
    calados &= total;                            // alarme que terminou volta a poder tocar
    if (testeAte && (int32_t)(t - testeAte) >= 0) testeAte = 0;
    if (testeGrupoAte && (int32_t)(t - testeGrupoAte) >= 0) testeGrupoAte = 0;
    if (sireneOffAte && (int32_t)(t - sireneOffAte) >= 0) sireneOffAte = 0;   // prazo acabou: volta sozinha
    bool sireneOff = sireneOffAte != 0;
    bool teste = testeAte != 0 || testeGrupoAte != 0;
    uint16_t somMapa = c.sireneRemota ? total : mapa;
    bool somTeste = teste || (testeRemoto && c.sireneRemota);   // teste toca mesmo com a sirene desabilitada
    est.teste = teste; est.silenciado = total && !(total & ~calados);
    est.remoto = remoto != 0; est.erroGrupo = sumido; if (sumido) erro = true;
    bool aquecendo = est.aquecendo && c.s[GAS].on;
    SOLTA();

    // LED: alarme > erro > ok. Desligado 0 = aceso direto; ligado 0 = apagado.
    uint8_t modo = (total || teste || testeRemoto) ? 2 : erro ? 1 : 0;
    CfgLed l = modo == 2 ? c.ledAlarme : modo == 1 ? c.ledErro : c.ledOk;
    if (modo != modoAntes) { modoAntes = modo; ledOn = true; tLed = millis(); }
    if (!l.on) ledOn = false;
    else if (!l.off) ledOn = true;
    else if (millis() - tLed >= (ledOn ? l.on : l.off)) { ledOn = !ledOn; tLed = millis(); }
    digitalWrite(PIN_LED, ledOn ? HIGH : LOW);

    // LED RGB da placa: so para diagnostico com a tampa aberta (brilho baixo)
    uint32_t cor = 0;                            // 0xRRGGBB
    if (c.rgb) {
      if (modo == 2) cor = ledOn ? 0x280000 : 0x030000;   // alarme ou teste: vermelho piscando junto com o LED
      else if (erro) cor = 0x1E1000;                       // erro: amarelo
      else if (sireneOff) cor = 0x1C0020;                  // sirene desabilitada: magenta
      else if (aquecendo) cor = 0x000028;                  // MQ-135 aquecendo: azul
      else cor = 0x002200;                                 // tudo certo: verde
    }
    if (cor != corAntes) { rgbLedWrite(RGB_BUILTIN, cor >> 16, (cor >> 8) & 0xFF, cor & 0xFF); corAntes = cor; }

    bool som = c.buzOn && (somTeste || (!sireneOff && (somMapa & ~calados))) && (millis() / 300) % 2 == 0;
    if (som != somAntes) {
      if (buzAtivoBoot) digitalWrite(PIN_BUZ, som ? HIGH : LOW);   // ativo: so liga e desliga
      else ledcWriteTone(PIN_BUZ, som ? c.buzFreq : 0);          // passivo: gera o tom
      somAntes = som;
    }

    if (digitalRead(PIN_BOOT) == LOW) {          // resgate
      if (!tBoot) tBoot = marca();
      else if (millis() - tBoot > 5000) {
        TRAVA();
        cfg.ssid = ""; cfg.wsenha = ""; cfg.dhcp = true; cfg.senha = SENHA_PADRAO; grava();
        SOLTA();
        ESP.restart();
      }
    } else tBoot = 0;
    transmiteGrupo();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// =====================================================================
//  Wi-Fi
// =====================================================================
String hostLocal() {                             // "Sala 1" -> "sala-1" (http://sala-1.local)
  String h;
  for (size_t i = 0; i < cfg.nome.length(); i++) {
    char ch = tolower(cfg.nome[i]);
    if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) h += ch;
    else if (h.length() && !h.endsWith("-")) h += '-';
  }
  while (h.endsWith("-")) h.remove(h.length() - 1);
  return h.length() ? h : idChip;
}

void conectaWifi() {
  if (!cfg.dhcp) {
    IPAddress a, g, m, d; a.fromString(cfg.ip); g.fromString(cfg.gw); m.fromString(cfg.masc);
    if (cfg.dns.length()) d.fromString(cfg.dns); else d = g;
    WiFi.config(a, g, m, d);
  }
  WiFi.begin(cfg.ssid.c_str(), cfg.wsenha.length() ? cfg.wsenha.c_str() : nullptr);
}

void ligaAp() {
  WiFi.mode(WIFI_AP_STA);
  String n = idChip; n.replace("aurora-", "Aurora-");
  WiFi.softAP(n.c_str(), cfg.senha.c_str(), canalAp);   // mesmo canal do roteador: o grupo continua conversando
  apLigado = true;
  Serial.println("Rede propria ligada: " + n + " | http://" + WiFi.softAPIP().toString());
}

void cuidaWifi() {
  static uint32_t semRede = 0, tTenta = 0, comRede = 0; static bool antes = false;
  bool con = WiFi.status() == WL_CONNECTED;
  uint32_t t = millis();
  if (con) {
    semRede = 0;
    if (!antes) {
      comRede = t;
      Serial.println("Wi-Fi conectado: http://" + WiFi.localIP().toString());
      MDNS.end(); if (MDNS.begin(hostLocal().c_str())) MDNS.addService("http", "tcp", 80);
      configTzTime("<-03>3", "pool.ntp.org", "time.google.com");
      uint8_t ch = WiFi.channel();
      if (ch >= 1 && ch <= 13 && ch != canalAp) { canalAp = ch; prefs.putUChar("canal", ch); }
    }
    if (apLigado && t - comRede > 60000 && WiFi.softAPgetStationNum() == 0) { WiFi.softAPdisconnect(true); WiFi.mode(WIFI_STA); apLigado = false; }
  } else {
    // o nucleo nao reconecta sozinho (ver setup): ele procuraria a rede sem parar, trocando de
    // canal, e o grupo perderia mensagens justamente com o roteador fora
    if (!semRede) { semRede = t = marca(); tTenta = antes ? t - 27000 : t; }   // caiu agora: tenta em 3 s
    if (!apLigado && (!cfg.ssid.length() || t - semRede > 30000)) ligaAp();
    // com alguem na rede propria, espera mais: a troca de canal derruba a pagina por alguns segundos
    uint32_t pausa = apLigado && WiFi.softAPgetStationNum() > 0 ? 180000UL : 30000UL;
    if (cfg.ssid.length() && t - tTenta > pausa) { tTenta = t; WiFi.disconnect(); conectaWifi(); }
  }
  antes = con;
}

// =====================================================================
//  MQTT: <topico>/status (online/offline), /telemetria, /alarme, /sirene; recebe /comando
// =====================================================================
void poeSensores(JsonObject o, const Estado &e, const CfgCtrl &c) {
  for (int i = 0; i < NS; i++) {
    if (!c.s[i].on || isnan(e.valor[i])) o[CHAVE[i]] = nullptr;
    else o[CHAVE[i]] = roundf(e.valor[i] * 10) / 10.0f;
  }
}

bool publica(const char *sub, JsonDocument &d, bool retem) {
  String s; serializeJson(d, s);
  String t = cfg.topico + "/" + sub;
  return mqtt.publish(t.c_str(), s.c_str(), retem);
}

void despedeMqtt() {                            // saida limpa nao dispara o "offline" automatico do servidor
  if (!mqtt.connected()) return;
  mqtt.publish((cfg.topico + "/status").c_str(), "offline", true);
  mqtt.disconnect();
}

void baseMsg(JsonDocument &d) {
  d["id"] = idChip; d["nome"] = cfg.nome;
  time_t a = time(nullptr);
  if (a > 1700000000) d["ts"] = (uint32_t)a; else d["ts"] = nullptr;
}

// Comandos do servidor: {"acao":"silenciar"}, {"acao":"desabilitar","minutos":60}, {"acao":"habilitar"}
// em <topico>/comando (so este sensor) ou no topico para todos (repassado ao grupo por ESP-NOW)
void aplicaComando(const String &acao, float minutos, bool deTodos, const char *origem) {
  if (acao == "silenciar") { TRAVA(); pedeSilencio = true; SOLTA(); if (deTodos) avisaGrupo(MSG_SILENCIO); }
  else if (acao == "desabilitar") {
    uint32_t seg = (uint32_t)lroundf(constrain(minutos, 0.1f, 1440.0f) * 60);
    TRAVA(); sireneOffAte = (millis() + seg * 1000UL) | 1; sireneOrigem = origem; SOLTA();
    if (deTodos) avisaGrupo(MSG_COMANDO, CMD_DESABILITA, seg);
  } else if (acao == "habilitar") {
    TRAVA(); sireneOffAte = 0; SOLTA();
    if (deTodos) avisaGrupo(MSG_COMANDO, CMD_HABILITA, 0);
  }
}
void chegouMqtt(char *topico, uint8_t *dados, unsigned int len) {
  JsonDocument j;
  if (len > 256 || deserializeJson(j, dados, len)) return;
  String acao = j["acao"] | "";
  float min = j["minutos"] | 60.0f;
  if (!isfinite(min) || min <= 0) return;
  aplicaComando(acao, min, cfg.topicoTodos.length() && cfg.topicoTodos == topico, "servidor");
}

void cuidaMqtt() {
  static uint32_t tTenta = 0, tEnvia = 0, espera = 0; static int mapaAntes = -1, sirAntes = -1; static uint32_t offAntes = 0;
  if (!cfg.mqttOn) { erroMqtt = ""; if (mqtt.connected()) mqtt.disconnect(); return; }
  if (WiFi.status() != WL_CONNECTED) { erroMqtt = "sem Wi-Fi"; return; }
  if (!mqtt.connected()) {
    if (millis() - tTenta < espera) return;
    tTenta = millis(); espera = 15000;
    if (cfg.tls) {
      if (!caPem.length()) { erroMqtt = "TLS ligado sem certificado"; return; }
      if (time(nullptr) < 1700000000) { erroMqtt = "aguardando a hora da internet para o TLS"; espera = 3000; return; }
      netTls.setCACert(caPem.c_str()); netTls.setConnectionTimeout(4000); netTls.setHandshakeTimeout(8); mqtt.setClient(netTls);
    } else { netSimples.setConnectionTimeout(3000); mqtt.setClient(netSimples); }
    mqtt.setServer(cfg.host.c_str(), cfg.porta); mqtt.setSocketTimeout(4); mqtt.setKeepAlive(30);
    String st = cfg.topico + "/status";
    bool ok = mqtt.connect(idChip.c_str(), cfg.muser.length() ? cfg.muser.c_str() : nullptr,
                           cfg.msenha.length() ? cfg.msenha.c_str() : nullptr, st.c_str(), 1, true, "offline");
    if (!ok) {
      int e = mqtt.state();
      erroMqtt = e == 4 || e == 5 ? "usuário ou senha recusados" : "servidor não responde (código " + String(e) + ")";
      return;
    }
    mqtt.publish(st.c_str(), "online", true);
    mqtt.setCallback(chegouMqtt);
    mqtt.subscribe((cfg.topico + "/comando").c_str());
    if (cfg.topicoTodos.length()) mqtt.subscribe(cfg.topicoTodos.c_str());
    erroMqtt = ""; mapaAntes = -1; sirAntes = -1; tEnvia = millis() - cfg.intervalo * 1000UL;
  }
  mqtt.loop();
  TRAVA(); Estado e = est; SOLTA();
  if (!e.lido) return;
  int mapa = 0;
  for (int i = 0; i < NS; i++) if (e.al[i]) mapa |= 1 << i;
  TRAVA(); uint32_t off = sireneOffAte; String org = sireneOrigem; SOLTA();
  bool prazoNovo = off && sirAntes == 1 && abs((int32_t)(off - offAntes)) > 2000;   // 2 s: ignora as repeticoes do grupo
  if ((int)(off != 0) != sirAntes || prazoNovo) {   // estado ou prazo da sirene mudou: avisa o servidor
    JsonDocument d; baseMsg(d); d["habilitada"] = off == 0;
    if (off) { d["restante_s"] = faltaS(off); d["origem"] = org; }
    if (publica("sirene", d, true)) { sirAntes = off != 0; offAntes = off; }
  }
  if (mapa != mapaAntes) {                       // mudou: avisa na hora
    JsonDocument d; baseMsg(d); d["ativo"] = mapa != 0;
    JsonArray l = d["sensores"].to<JsonArray>();
    for (int i = 0; i < NS; i++) if (e.al[i]) l.add(CHAVE[i]);
    poeSensores(d["valores"].to<JsonObject>(), e, cfg.c);
    if (publica("alarme", d, true)) mapaAntes = mapa;
  }
  if (millis() - tEnvia >= cfg.intervalo * 1000UL) {
    tEnvia = millis();
    JsonDocument d; baseMsg(d);
    poeSensores(d.as<JsonObject>(), e, cfg.c);
    d["gas_v"] = cfg.c.s[GAS].on ? roundf(e.vAO * 1000) / 1000.0f : 0;
    d["alarme"] = mapa != 0; d["teste"] = e.teste; d["remoto"] = e.remoto; d["sirene"] = off == 0;
    d["rssi"] = WiFi.RSSI(); d["uptime"] = ligadoHa(); d["fw"] = VERSAO;
    publica("telemetria", d, false);
  }
}

// =====================================================================
//  Pagina web
// =====================================================================
bool autorizado() { return web.authenticate("admin", cfg.senha.c_str()); }
bool entra(bool escrita) {
  if (!autorizado()) { web.requestAuthentication(DIGEST_AUTH, "Aurora Sensor"); return false; }
  // cabecalho proprio: impede que outro site mande comandos pelo navegador
  if (escrita && web.header("X-Aurora") != "1") { web.send(403, "application/json", "{\"erro\":\"Pedido recusado.\"}"); return false; }
  return true;
}
void responde(int cod, JsonDocument &d) {
  String s; serializeJson(d, s);
  web.sendHeader("Cache-Control", "no-store"); web.send(cod, "application/json", s);
}
void respondeErro(const String &m) { JsonDocument d; d["erro"] = m; responde(400, d); }

void rotaEstado() {
  if (!entra(false)) return;
  TRAVA(); Estado e = est; SOLTA();
  JsonDocument d;
  d["nome"] = cfg.nome; d["id"] = idChip; d["fw"] = VERSAO; d["uptime"] = ligadoHa();
  d["senhaPadrao"] = cfg.senha == SENHA_PADRAO;
  JsonObject w = d["wifi"].to<JsonObject>();
  bool con = WiFi.status() == WL_CONNECTED;
  w["con"] = con; w["ssid"] = cfg.ssid; w["ip"] = con ? WiFi.localIP().toString() : String(""); w["rssi"] = con ? WiFi.RSSI() : 0;
  w["ap"] = apLigado; w["local"] = hostLocal() + ".local";
  d["mqtt"]["on"] = cfg.mqttOn; d["mqtt"]["con"] = mqtt.connected(); d["mqtt"]["erro"] = erroMqtt;
  for (int i = 0; i < NS; i++) {
    JsonObject s = d["sens"][CHAVE[i]].to<JsonObject>();
    s["on"] = cfg.c.s[i].on; s["ok"] = e.ok[i]; s["al"] = e.al[i];
    if (isnan(e.valor[i])) { s["valor"] = nullptr; s["bruto"] = nullptr; }
    else { s["valor"] = roundf(e.valor[i] * 10) / 10.0f; s["bruto"] = roundf(e.bruto[i] * 100) / 100.0f; }
  }
  JsonObject g = d["sens"]["gas"];
  g["v"] = roundf(e.vAO * 1000) / 1000.0f; g["cal"] = cfg.c.r0 > 0; g["aquece"] = e.aquecendo;
  d["silenciado"] = e.silenciado; d["teste"] = e.teste; d["buzzer"] = cfg.c.buzOn; d["lido"] = e.lido;
  TRAVA(); uint32_t off = sireneOffAte; String org = sireneOrigem; SOLTA();
  d["sireneOff"] = faltaS(off); d["sireneOrigem"] = org;
  JsonObject gr = d["grupo"].to<JsonObject>();
  gr["on"] = grupoAtivo; gr["remoto"] = e.remoto; gr["erro"] = e.erroGrupo; gr["canal"] = canalAp; gr["mac"] = macTexto(meuMac); gr["recusadas"] = nowRecusadas;
  JsonArray l = gr["pares"].to<JsonArray>();
  TRAVA(); Par cp[MAX_PARES]; memcpy(cp, pares, sizeof cp); SOLTA();
  uint32_t t = millis();
  for (auto &p : cp) {
    if (!p.usado) continue;
    JsonObject o = l.add<JsonObject>();
    o["mac"] = macTexto(p.mac); o["nome"] = p.nome;
    o["online"] = p.visto && t - p.visto < ONLINE_MS;
    if (p.visto) o["visto"] = (t - p.visto) / 1000; else o["visto"] = nullptr;
    JsonArray a = o["alarmes"].to<JsonArray>();
    for (int i = 0; i < NS; i++) {
      if (p.mapa & (1 << i)) a.add(CHAVE[i]);
      if (p.v[i] == INT16_MIN) o["v"][CHAVE[i]] = nullptr; else o["v"][CHAVE[i]] = p.v[i] / 10.0f;
    }
    o["teste"] = (p.flags & F_TESTE_GRUPO) != 0; o["erro"] = (p.flags & F_ERRO) != 0;
  }
  responde(200, d);
}

void rotaCfgLe() { if (!entra(false)) return; JsonDocument d; cfgJson(cfg, d, false); responde(200, d); }

void rotaCfgGrava() {
  if (!entra(true)) return;
  JsonDocument j;
  if (web.arg("plain").length() > 8000 || deserializeJson(j, web.arg("plain")) || !j.is<JsonObject>()) { respondeErro("Dados inválidos."); return; }
  j.remove("r0");                                // so a rotina de calibracao mexe nisso
  Cfg n = cfg;
  String e = aplica(n, j.as<JsonVariantConst>());
  if (e.length()) { respondeErro(e); return; }
  if (j["mqtt"]["ca"].is<const char *>()) {
    String c = j["mqtt"]["ca"].as<String>(); c.trim();
    if (c.length() > 3800) { respondeErro("Certificado longo demais."); return; }
    if (c.length() && c.indexOf("-----BEGIN CERTIFICATE-----") < 0) { respondeErro("O certificado precisa estar no formato PEM."); return; }
    if (c.length()) { caPem = c + "\n"; prefs.putString("ca", caPem); }
  }
  bool reinicia = !j["rede"].isNull() || !j["nome"].isNull() || n.senha != cfg.senha || n.c.buzAtivo != buzAtivoBoot;
  if (!j["mqtt"].isNull()) despedeMqtt();        // antes da troca: usa o topico antigo
  bool outroGrupo = n.grupoNome != cfg.grupoNome || n.grupoSenha != cfg.grupoSenha;
  TRAVA();
  cfg = n; preparaGrupo(); bool gravou = grava();
  // trocou de grupo: os sensores do grupo antigo ficariam na lista como "sem contato"
  if (outroGrupo) { for (auto &p : pares) p.usado = false; paresMudou = true; }
  SOLTA();
  if (!gravou) { respondeErro("Não consegui gravar na memória."); return; }
  JsonDocument d; d["ok"] = true; d["reinicia"] = reinicia; responde(200, d);
  if (reinicia) reiniciaEm = millis() + 1500;
}

void rotaAcao() {
  if (!entra(true)) return;
  JsonDocument j; deserializeJson(j, web.arg("plain"));
  String a = j["acao"] | "";
  JsonDocument d; d["ok"] = true;
  if (a == "teste") { TRAVA(); testeAte = (millis() + TESTE_MS) | 1; SOLTA(); d["buzzer"] = cfg.c.buzOn; }
  else if (a == "silencia") { TRAVA(); pedeSilencio = true; SOLTA(); avisaGrupo(MSG_SILENCIO); }
  else if (a == "habilitaSirene") { TRAVA(); sireneOffAte = 0; SOLTA(); }
  else if (a == "testeGrupo") {
    if (!grupoAtivo) { respondeErro("O grupo está desligado."); return; }
    TRAVA(); testeAte = testeGrupoAte = (millis() + TESTE_MS) | 1; SOLTA(); d["buzzer"] = cfg.c.buzOn;
  }
  else if (a == "esquecePar") {
    uint8_t m[6];
    if (!macDeTexto(j["mac"] | "", m)) { respondeErro("Sensor inválido."); return; }
    TRAVA(); for (auto &p : pares) if (p.usado && !memcmp(p.mac, m, 6)) { p.usado = false; paresMudou = true; } SOLTA();
  }
  else if (a == "reinicia") reiniciaEm = millis() + 1000;
  else if (a == "calibraGas") {
    TRAVA(); float r = est.r; bool aq = est.aquecendo; SOLTA();
    if (!cfg.c.s[GAS].on) { respondeErro("O sensor de gás está desabilitado."); return; }
    if (aq) { respondeErro("O sensor ainda está aquecendo. Espere 3 minutos depois de ligar."); return; }
    if (!(r > 0)) { respondeErro("Sem leitura do sensor de gás."); return; }
    TRAVA(); cfg.c.r0 = r; bool ok = grava(); SOLTA();
    if (!ok) { respondeErro("Não consegui gravar na memória."); return; }
  } else { respondeErro("Ação desconhecida."); return; }
  responde(200, d);
}

bool otaLiberada = false;
void rotaOtaDados() {
  HTTPUpload &u = web.upload();
  if (u.status == UPLOAD_FILE_START) {
    otaLiberada = autorizado() && web.header("X-Aurora") == "1";
    if (otaLiberada) Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (!otaLiberada) return;
  else if (u.status == UPLOAD_FILE_WRITE) Update.write(u.buf, u.currentSize);
  else if (u.status == UPLOAD_FILE_END) Update.end(true);
  else if (u.status == UPLOAD_FILE_ABORTED) Update.abort();
}
void rotaOtaFim() {
  if (!entra(true)) return;
  if (!otaLiberada || Update.hasError() || !Update.isFinished()) { respondeErro("Arquivo recusado. O programa atual foi mantido."); return; }
  JsonDocument d; d["ok"] = true; d["reinicia"] = true; responde(200, d);
  reiniciaEm = millis() + 1500;
}

// =====================================================================
void setup() {
  pinMode(PIN_BUZ, OUTPUT); digitalWrite(PIN_BUZ, LOW);
  pinMode(PIN_LED, OUTPUT); digitalWrite(PIN_LED, HIGH);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  Serial.begin(115200);
  trava = xSemaphoreCreateMutex();
  for (int i = 0; i < NS; i++) { est.bruto[i] = est.valor[i] = NAN; est.ok[i] = true; est.al[i] = false; }
  est.aquecendo = true;

  char b[20]; uint64_t m = ESP.getEfuseMac();
  snprintf(b, sizeof b, "aurora-%02x%02x%02x", (unsigned)(m >> 24) & 0xFF, (unsigned)(m >> 32) & 0xFF, (unsigned)(m >> 40) & 0xFF);
  idChip = b;
  prefs.begin("aurora", false);
  carrega();
  bootCont = prefs.getUInt("boot", 0) + 1; prefs.putUInt("boot", bootCont);   // contador anti-repeticao
  canalAp = prefs.getUChar("canal", 1);
  carregaPares();
  preparaGrupo();
  Serial.println("\nAurora Sensor " VERSAO " | " + idChip);

  buzAtivoBoot = cfg.c.buzAtivo;
  if (!buzAtivoBoot) { ledcAttach(PIN_BUZ, cfg.c.buzFreq, 10); ledcWriteTone(PIN_BUZ, 0); }
  dht.begin();
  xTaskCreate(tarefaControle, "controle", 8192, nullptr, 3, nullptr);

  WiFi.persistent(false);
  WiFi.setHostname(hostLocal().c_str());
  WiFi.mode(WIFI_STA); WiFi.setSleep(false);
  WiFi.setAutoReconnect(false);                  // quem reconecta e cuidaWifi()
  WiFi.macAddress(meuMac);
  if (esp_now_init() == ESP_OK) {
    esp_now_register_recv_cb(recebeNow);
    esp_now_peer_info_t p; memset(&p, 0, sizeof p);
    memcpy(p.peer_addr, BCAST, 6); p.channel = 0; p.ifidx = WIFI_IF_STA; p.encrypt = false;
    nowOk = esp_now_add_peer(&p) == ESP_OK;
  }
  if (!nowOk) Serial.println("ESP-NOW nao iniciou: o grupo fica desligado");
  if (cfg.ssid.length()) conectaWifi();

  mqtt.setClient(netSimples);
  mqtt.setBufferSize(1024);
  const char *cab[] = {"X-Aurora"};
  web.collectHeaders(cab, 1);
  web.on("/", HTTP_GET, []() { if (!entra(false)) return; web.sendHeader("Cache-Control", "no-store"); web.send_P(200, "text/html; charset=utf-8", PAGINA); });
  web.on("/api/estado", HTTP_GET, rotaEstado);
  web.on("/api/config", HTTP_GET, rotaCfgLe);
  web.on("/api/config", HTTP_POST, rotaCfgGrava);
  web.on("/api/acao", HTTP_POST, rotaAcao);
  web.on("/api/atualiza", HTTP_POST, rotaOtaFim, rotaOtaDados);
  web.onNotFound([]() { web.send(404, "text/plain", "Nao encontrado"); });
  web.begin();
}

void loop() {
  ligadoHa();                                    // precisa ver cada volta do millis()
  web.handleClient();
  cuidaWifi();
  cuidaMqtt();
  cuidaGrupo();
  bool e = WiFi.status() != WL_CONNECTED || (cfg.mqttOn && !mqtt.connected());
  TRAVA(); erroRede = e; SOLTA();
  if (reiniciaEm && (int32_t)(millis() - reiniciaEm) >= 0) { despedeMqtt(); delay(100); ESP.restart(); }
  delay(2);
}

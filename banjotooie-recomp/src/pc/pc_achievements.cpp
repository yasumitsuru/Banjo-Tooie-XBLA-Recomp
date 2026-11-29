// CONQUISTAS no PC (M04, C-6). Ver pc_achievements.h.
#include "pc_achievements.h"

#include <rex/kernel/xam/apps/xgi_app.h>
#include <rex/logging.h>
#include <rex/system/kernel_state.h>
#include <rex/system/util/xdbf_utils.h>
#include <rex/system/xcontent.h>

#include <ctime>
#include <fstream>
#include <iomanip>
#include <map>
#include <mutex>
#include <optional>
#include <sstream>

#include "pc_lang.h"
#include "pc_log.h"
#include "pc/rexliveless/core/achievement_bus.h"

namespace fs = std::filesystem;

namespace pc::achievements {
namespace {

std::mutex g_mu;
fs::path g_file;
std::map<uint32_t, std::string> g_unlocked;  // id -> data

void LoadLocked() {
  g_unlocked.clear();
  std::ifstream in(g_file);
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty() || line[0] == '#') continue;
    std::istringstream s(line);
    uint32_t id = 0;
    if (!(s >> id)) continue;
    std::string when;
    std::getline(s >> std::ws, when);
    g_unlocked[id] = when;
  }
}

void SaveLocked() {
  if (g_file.empty()) return;
  std::error_code ec;
  fs::create_directories(g_file.parent_path(), ec);
  fs::path tmp = g_file;
  tmp += ".tmp";
  {
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    out << "# Conquistas obtidas neste PC (id e data). Banjo-Tooie PT-BR Recompiled.\n";
    for (const auto& [id, when] : g_unlocked) out << id << '\t' << when << '\n';
  }
  fs::rename(tmp, g_file, ec);
}

std::string Now() {
  std::time_t t = std::time(nullptr);
  std::tm lt{};
  localtime_s(&lt, &t);
  char b[32];
  std::strftime(b, sizeof b, "%Y-%m-%d %H:%M", &lt);
  return b;
}

// Missão 02 (RexLiveless): "AAAA-MM-DD HH:MM" (hora local, como em conquistas.txt) → FILETIME UTC.
// 0 se a data não puder ser lida.
uint64_t WhenToFiletime(const std::string& when) {
  std::tm tm{};
  std::istringstream s(when);
  s >> std::get_time(&tm, "%Y-%m-%d %H:%M");
  if (s.fail()) return 0;
  tm.tm_isdst = -1;
  const std::time_t t = std::mktime(&tm);
  if (t == static_cast<std::time_t>(-1) || t < 0) return 0;
  return (static_cast<uint64_t>(t) + 11644473600ull) * 10000000ull;
}

void Record(uint32_t id, const char* how) {
  bool fresh = false;
  std::string when;
  {
    std::lock_guard lk(g_mu);
    if (!g_unlocked.count(id)) {
      g_unlocked[id] = Now();
      SaveLocked();
      fresh = true;
    }
    when = g_unlocked[id];
  }
  pc::log::Event("conquista", "id " + std::to_string(id) + (fresh ? " obtida" : " já obtida") +
                                  " (" + how + ")");
  // Missão 02 (RexLiveless): o port continua o único dono do callback do SDK e republica o evento no
  // barramento de vários consumidores (Guide/serviço online futuros). Só enfileira: não bloqueia a
  // thread do jogo. Sem consumidores (build padrão) o evento é só contado.
  // Nada daqui pode escapar para o SDK (thread do jogo): numa falha o evento só não chega aos
  // consumidores; o registro em conquistas.txt já foi feito acima.
  try {
    banjotooie::rexliveless::AchievementBus::Instance().Publish({id, WhenToFiletime(when), fresh});
  } catch (...) {
  }
}

// A tabela XDBF do default.xex tem o idioma 9 (português), mas com o texto em inglês: a
// tradução da pessoa não cobre as conquistas. Na versão PT-BR o port usa estes textos curtos
// (cabem numa linha do menu), com os termos que a tradução da pessoa já usa (NOTAS, JINJO,
// INIMIGOS, MINAS, LAGOA, COLISEU; OLD KING COAL, KICKBALL, BALLOON BURST, CLINKERS e
// STOP 'N' SWOP ficam em inglês como nela). A versão global mostra o texto original do XEX.
struct PtBr {
  uint16_t id;
  const char* name;
  const char* description;
};
constexpr PtBr kPtBr[] = {
    // nomes até 20 letras e descrições até ~23: o menu do jogo quebra a linha acima de ~22-24
    // letras (captura de 2026-11-14, _audit/out/m04/E/conquistas5)
    {52, "KLUNGO NOCAUTEADO", "DERROTE O KLUNGO."},
    {53, "CAÇA AO TESOURO", "NOTA, OVO, PENA, JINJO."},
    {54, "SURRA GERAL", "DERROTE 20 INIMIGOS."},
    {55, "ALMA VELHA E ALEGRE", "VENÇA O OLD KING COAL."},
    {56, "CHOCANDO O FUTURO", "SEPARE BANJO E KAZOOIE."},
    {57, "FARTURA DE LULAS", "CONGELE OS POLVOS."},
    {58, "ESTÁ VIVO!", "RESSUSCITE O SABREMAN."},
    {59, "DEPOIS DA TEMPESTADE", "FAÇA UM ARCO-ÍRIS."},
    {60, "MEU ARQUI-INIMIGO", "VENÇA A GRUNTY NO FIM."},
    {61, "PONTOS VALEM PRÊMIOS", "BALLOON BURST: 60 PTS"},
    {62, "ACHAM QUE ACABOU...", "VENÇA O KICKBALL FINAL"},
    {63, "FOGO NELES!", "20 ULCERS, CLINKERS..."},
};

void OnWritten(uint32_t user_index, uint32_t id) {
  (void)user_index;
  Record(id, "XGIUserWriteAchievements");
}

// Missão 02 (RexLiveless): catálogo para o barramento (mesma fonte de List(), com os campos que a API
// de conquistas do RexLiveless pede: id da imagem, descrição bloqueada, flags e data em FILETIME).
std::vector<banjotooie::rexliveless::AchievementRecord> CatalogRecords() {
  std::vector<banjotooie::rexliveless::AchievementRecord> out;
  auto* ks = rex::system::kernel_state();
  if (!ks) return out;
  const rex::system::util::XdbfGameData db = ks->title_xdbf();
  if (!db.is_valid()) return out;
  const bool en = pc::lang::English();
  const auto lang = db.GetExistingLanguage(en ? rex::system::XLanguage::kEnglish
                                              : rex::system::XLanguage::kPortuguese);
  std::lock_guard lk(g_mu);
  for (const auto& e : db.GetAchievements()) {
    banjotooie::rexliveless::AchievementRecord r;
    r.id = e.id;
    r.name = db.GetStringTableEntry(lang, e.label_id);
    r.description = db.GetStringTableEntry(lang, e.description_id);
    r.locked_description = db.GetStringTableEntry(lang, e.unachieved_id);
    if (!en)
      for (const auto& t : kPtBr)
        if (t.id == e.id) {
          r.name = t.name;
          r.description = t.description;
          r.locked_description = t.description;  // a tabela PT-BR do port tem um texto só
        }
    r.image_id = e.image_id;
    r.gamerscore = e.gamerscore;
    r.flags = e.flags;
    const auto f = g_unlocked.find(e.id);
    r.unlocked = f != g_unlocked.end();
    if (r.unlocked) r.unlock_filetime = WhenToFiletime(f->second);
    out.push_back(std::move(r));
  }
  return out;
}

std::optional<std::vector<uint8_t>> CatalogImage(uint32_t image_id) {
  auto* ks = rex::system::kernel_state();
  if (!ks) return std::nullopt;
  const rex::system::util::XdbfGameData db = ks->title_xdbf();
  if (!db.is_valid()) return std::nullopt;
  const auto block = db.GetEntry(rex::system::util::XdbfSection::kImage, image_id);
  if (!block || block.size == 0) return std::nullopt;
  return std::vector<uint8_t>(block.buffer, block.buffer + block.size);
}

}  // namespace

void Install(const fs::path& user_data_root) {
  {
    std::lock_guard lk(g_mu);
    g_file = user_data_root / "conquistas.txt";
    LoadLocked();
  }
  rex::kernel::xam::apps::SetAchievementWrittenCallback(&OnWritten);
  banjotooie::rexliveless::AchievementBus::Instance().SetCatalog(&CatalogRecords, &CatalogImage);
}

std::vector<Item> List() {
  std::vector<Item> out;
  auto* ks = rex::system::kernel_state();
  if (!ks) return out;
  const rex::system::util::XdbfGameData db = ks->title_xdbf();
  if (!db.is_valid()) return out;
  const auto want = pc::lang::English() ? rex::system::XLanguage::kEnglish
                                        : rex::system::XLanguage::kPortuguese;
  const auto lang = db.GetExistingLanguage(want);
  std::lock_guard lk(g_mu);
  for (const auto& e : db.GetAchievements()) {
    Item it;
    it.id = e.id;
    it.name = db.GetStringTableEntry(lang, e.label_id);
    it.description = db.GetStringTableEntry(lang, e.description_id);
    if (!pc::lang::English())
      for (const auto& t : kPtBr)
        if (t.id == e.id) {
          it.name = t.name;
          it.description = t.description;
        }
    it.points = e.gamerscore;
    const auto f = g_unlocked.find(e.id);
    it.unlocked = f != g_unlocked.end();
    if (it.unlocked) it.when = f->second;
    out.push_back(std::move(it));
  }
  return out;
}

void SimulateUnlock(uint32_t id) { Record(id, "teste"); }

const fs::path& File() { return g_file; }

}  // namespace pc::achievements

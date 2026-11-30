// Sonda do ciclo de vida do ImGuiDialog (contrato em dialog_probe.h).
// Só cabeçalhos do SDK (imgui_dialog.h, imgui_drawer.h) e da biblioteca padrão.
#include "probe/dialog_probe.h"

#include <rex/ui/imgui_dialog.h>
#include <rex/ui/imgui_drawer.h>

#include <atomic>
#include <chrono>
#include <exception>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace banjotooie::rexliveless {

namespace {

constexpr int kDialogosPorCiclo = 8;  // N
constexpr int kCiclos = 3;
constexpr auto kPrazo = std::chrono::seconds(5);
constexpr auto kPasso = std::chrono::milliseconds(5);

// Contadores globais da sonda (atômicos: o destrutor/OnDraw rodam na thread da interface, a
// sonda lê da thread de automação). Cumulativos; a sonda trabalha com diferenças.
struct Contagem {
  std::atomic<int> criados{0};         // diálogos de teste construídos
  std::atomic<int> dtor_derivado{0};   // destrutores do derivado (DialogoSonda) de teste
  std::atomic<int> dtor_membro{0};     // destrutores do membro contável dos diálogos de teste
  std::atomic<int> on_close{0};        // OnClose dos diálogos de teste
  std::atomic<int> quadros{0};         // OnDraw da sentinela = quadros desenhados pelo drawer
  std::atomic<int> sentinela_viva{0};  // sentinelas construídas - destruídas
};
Contagem g;
std::atomic<bool> g_em_execucao{false};

// Membro com destrutor contável: só é destruído se o destrutor do DERIVADO rodar de verdade.
class MembroContavel {
 public:
  explicit MembroContavel(bool contar) : contar_(contar) {}
  MembroContavel(const MembroContavel&) = delete;
  MembroContavel& operator=(const MembroContavel&) = delete;
  ~MembroContavel() {
    if (contar_) ++g.dtor_membro;
  }

 private:
  bool contar_;
};

// Diálogo de teste: OnDraw não desenha nada (sem ImGui::*), então nada aparece na tela.
// `sentinela` = diálogo da própria sonda que só conta quadros (não entra nas contas dos testes).
class DialogoSonda final : public rex::ui::ImGuiDialog {
 public:
  DialogoSonda(rex::ui::ImGuiDrawer* drawer, bool sentinela)
      : ImGuiDialog(drawer), sentinela_(sentinela), membro_(!sentinela) {
    if (sentinela_) {
      ++g.sentinela_viva;
    } else {
      ++g.criados;
    }
  }
  ~DialogoSonda() override {
    if (sentinela_) {
      --g.sentinela_viva;
    } else {
      ++g.dtor_derivado;
    }
  }

  // Close() é protegido na base; só chamar na thread da interface.
  void PedirFechamento() { Close(); }

 protected:
  void OnClose() override {
    if (!sentinela_) ++g.on_close;
  }
  void OnDraw(ImGuiIO&) override {
    if (sentinela_) ++g.quadros;
  }

 private:
  bool sentinela_;
  MembroContavel membro_;
  // Alocação própria: com o destrutor do derivado pulado, esta memória vazaria.
  std::vector<int> carga_ = std::vector<int>(64, 7);
};

std::string Esc(const std::string& s) {
  std::string o;
  for (const char c : s) {
    if (c == '"' || c == '\\') {
      o += '\\';
      o += c;
    } else if (static_cast<unsigned char>(c) < 0x20) {
      o += ' ';
    } else {
      o += c;
    }
  }
  return o;
}

std::string Bool(bool v) { return v ? "true" : "false"; }

// Espera, com sleep curto, até pred() ou o prazo de 5 s. Devolve se pred() ficou verdadeiro.
template <typename Pred>
bool Esperar(Pred pred) {
  const auto fim = std::chrono::steady_clock::now() + kPrazo;
  while (!pred()) {
    if (std::chrono::steady_clock::now() >= fim) return false;
    std::this_thread::sleep_for(kPasso);
  }
  return true;
}

struct Instantaneo {
  int criados, dtor_derivado, dtor_membro, on_close, quadros;
};

Instantaneo Foto() {
  return {g.criados.load(), g.dtor_derivado.load(), g.dtor_membro.load(), g.on_close.load(),
          g.quadros.load()};
}

struct ResultadoCiclo {
  int ciclo = 0;
  int criados = 0;
  int dtor_derivado = 0;
  int dtor_membro = 0;
  int on_close = 0;
  int pendurados = 0;
  int quadros_depois = 0;
  long long ms = 0;
  bool concluiu_no_prazo = false;
  bool quadros_continuam = false;
  bool ok = false;
};

std::string CicloJson(const ResultadoCiclo& r) {
  return "{\"ciclo\":" + std::to_string(r.ciclo) + ",\"criados\":" + std::to_string(r.criados) +
         ",\"dtor_derivado\":" + std::to_string(r.dtor_derivado) +
         ",\"dtor_membro\":" + std::to_string(r.dtor_membro) +
         ",\"on_close\":" + std::to_string(r.on_close) +
         ",\"pendurados\":" + std::to_string(r.pendurados) +
         ",\"quadros_depois\":" + std::to_string(r.quadros_depois) +
         ",\"concluiu_no_prazo\":" + Bool(r.concluiu_no_prazo) +
         ",\"quadros_continuam\":" + Bool(r.quadros_continuam) +
         ",\"ms\":" + std::to_string(r.ms) + ",\"ok\":" + Bool(r.ok) + "}";
}

std::string ErroJson(const std::string& erro) {
  return "{\"ok\":false,\"erro\":\"" + Esc(erro) + "\"}";
}

}  // namespace

std::string RunDialogLifecycleProbe(rex::ui::ImGuiDrawer* drawer,
                                    const std::function<void(std::function<void()>)>& run_in_ui) {
  if (!drawer || !run_in_ui) return ErroJson("drawer ou run_in_ui nulo");

  bool esperado = false;
  if (!g_em_execucao.compare_exchange_strong(esperado, true)) {
    return ErroJson("sonda de dialogos ja esta em execucao");
  }
  struct Liberar {
    ~Liberar() { g_em_execucao.store(false); }
  } liberar;

  // Uma execução anterior que estourou o prazo pode ter deixado diálogos aguardando o próximo
  // quadro; misturar as contas daria um resultado enganoso.
  if (g.criados.load() != g.dtor_derivado.load() || g.sentinela_viva.load() != 0) {
    return ErroJson("execucao anterior deixou dialogos pendurados (criados != destruidos)");
  }

  std::string erro;
  // Executa na thread da interface (síncrono). Exceção vira erro textual, nunca escapa da sonda.
  auto na_ui = [&](std::function<void()> f) -> bool {
    try {
      run_in_ui(std::move(f));
      return true;
    } catch (const std::exception& e) {
      erro = std::string("excecao em run_in_ui: ") + e.what();
    } catch (...) {
      erro = "excecao desconhecida em run_in_ui";
    }
    return false;
  };

  // Sentinela: conta os quadros do drawer. Só é tocada dentro de run_in_ui (e apagada por Draw()).
  DialogoSonda* sentinela = nullptr;
  if (!na_ui([&] { sentinela = new DialogoSonda(drawer, /*sentinela=*/true); })) {
    return ErroJson(erro);
  }

  auto fechar_sentinela = [&]() -> bool {
    if (!sentinela) return true;
    if (!na_ui([&] { sentinela->PedirFechamento(); })) return false;
    sentinela = nullptr;  // a partir daqui só o Draw() do drawer a apaga
    return Esperar([] { return g.sentinela_viva.load() == 0; });
  };

  const int quadros_ini = g.quadros.load();
  if (!Esperar([&] { return g.quadros.load() >= quadros_ini + 3; })) {
    // Sem quadros: nada seria apagado pelo `delete this`; não segue (a sentinela fica marcada
    // para fechar e sai no primeiro quadro que vier).
    fechar_sentinela();
    return ErroJson(
        "o ImGuiDrawer nao desenhou 3 quadros em 5 s (janela oculta ou sem apresentador?)");
  }

  std::vector<ResultadoCiclo> ciclos;
  const int base_criados = g.criados.load();
  const int base_dtor_derivado = g.dtor_derivado.load();
  const int base_dtor_membro = g.dtor_membro.load();
  const int base_on_close = g.on_close.load();

  for (int c = 1; c <= kCiclos; ++c) {
    ResultadoCiclo r;
    r.ciclo = c;
    const Instantaneo antes = Foto();
    const auto t0 = std::chrono::steady_clock::now();

    const bool ui_ok = na_ui([&] {
      std::vector<DialogoSonda*> v;
      v.reserve(kDialogosPorCiclo);
      for (int i = 0; i < kDialogosPorCiclo; ++i) v.push_back(new DialogoSonda(drawer, false));
      for (int i = 0; i < kDialogosPorCiclo; ++i) {
        if (i < kDialogosPorCiclo / 2) {
          // Fecha com Close(): o próximo Draw do drawer chama OnClose e faz `delete this`.
          v[i]->PedirFechamento();
        } else {
          // Apaga pela base, aqui mesmo (antes UB: o destrutor do derivado nem rodava).
          delete static_cast<rex::ui::ImGuiDialog*>(v[i]);
        }
      }
    });
    if (!ui_ok) {
      r.concluiu_no_prazo = false;
      ciclos.push_back(r);
      break;
    }

    r.concluiu_no_prazo = Esperar(
        [&] { return g.dtor_derivado.load() - antes.dtor_derivado >= kDialogosPorCiclo; });
    // Depois dos destrutores, o drawer precisa continuar desenhando (laço sem ponteiro solto).
    const int q = g.quadros.load();
    r.quadros_continuam = Esperar([&] { return g.quadros.load() >= q + 2; });

    const Instantaneo depois = Foto();
    r.criados = depois.criados - antes.criados;
    r.dtor_derivado = depois.dtor_derivado - antes.dtor_derivado;
    r.dtor_membro = depois.dtor_membro - antes.dtor_membro;
    r.on_close = depois.on_close - antes.on_close;
    r.pendurados = r.criados - r.dtor_derivado;
    r.quadros_depois = depois.quadros - q;
    r.ms = std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now() - t0)
               .count();
    r.ok = r.concluiu_no_prazo && r.quadros_continuam && r.criados == kDialogosPorCiclo &&
           r.dtor_derivado == kDialogosPorCiclo && r.dtor_membro == kDialogosPorCiclo &&
           r.on_close == kDialogosPorCiclo / 2 && r.pendurados == 0;
    ciclos.push_back(r);
    if (!r.ok) break;  // não empilhar mais diálogos em cima de uma falha
  }

  const bool sentinela_ok = fechar_sentinela();

  bool todos_ok = static_cast<int>(ciclos.size()) == kCiclos;
  std::string detalhe;
  for (const auto& r : ciclos) {
    todos_ok = todos_ok && r.ok;
    if (!detalhe.empty()) detalhe += ",";
    detalhe += CicloJson(r);
  }
  const int tot_criados = g.criados.load() - base_criados;
  const int tot_dtor_derivado = g.dtor_derivado.load() - base_dtor_derivado;
  const int tot_dtor_membro = g.dtor_membro.load() - base_dtor_membro;
  const int tot_on_close = g.on_close.load() - base_on_close;
  const int tot_pendurados = tot_criados - tot_dtor_derivado;
  const bool ok = erro.empty() && todos_ok && sentinela_ok && tot_pendurados == 0 &&
                  tot_dtor_derivado == kDialogosPorCiclo * kCiclos &&
                  tot_dtor_membro == kDialogosPorCiclo * kCiclos &&
                  tot_on_close == (kDialogosPorCiclo / 2) * kCiclos;

  return "{\"ok\":" + Bool(ok) + ",\"dialogos_por_ciclo\":" + std::to_string(kDialogosPorCiclo) +
         ",\"ciclos_previstos\":" + std::to_string(kCiclos) +
         ",\"ciclos_executados\":" + std::to_string(ciclos.size()) +
         ",\"totais\":{\"criados\":" + std::to_string(tot_criados) +
         ",\"dtor_derivado\":" + std::to_string(tot_dtor_derivado) +
         ",\"dtor_membro\":" + std::to_string(tot_dtor_membro) +
         ",\"on_close\":" + std::to_string(tot_on_close) +
         ",\"pendurados\":" + std::to_string(tot_pendurados) +
         "},\"quadros_sentinela\":" + std::to_string(g.quadros.load() - quadros_ini) +
         ",\"sentinela_destruida\":" + Bool(sentinela_ok) +
         ",\"erro\":\"" + Esc(erro) + "\",\"ciclos\":[" + detalhe + "]}";
}

}  // namespace banjotooie::rexliveless

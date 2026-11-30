// Sonda da camada de compatibilidade RexLiveless no runtime real (Missão 02; código próprio).
//
// Uso: banjotooie.exe --probe-rexliveless-compat <saida.json> --user_data_root=<pasta de teste>
// Roda depois de o jogo apresentar os primeiros quadros e confere, sem mudar o jogo nem saves:
//   - imports: os 46 __imp__ que o RexLiveless substitui existem no rexruntime.dll carregado
//     (porta desligada nunca autoriza; ligada só autorizaria com todos resolvidos);
//   - identidade: XUID do perfil do runtime = perfil offline dono dos saves; pasta de saves;
//   - conquistas: catálogo do barramento (nomes do jogo/PT-BR, ids de imagem) e ícones do XDBF
//     decodificados;
//   - texturas: criação/uso/liberação pelo ImmediateDrawer do app, na thread da interface;
//   - barramento: um evento sintético entregue a um consumidor de teste em outra thread;
//   - porta de entrada: fonte do menu de PC instalada e consultada pelo SDK.
// Missao 03: G1 dialogos (destruicao polimorfica no ImGuiDrawer real), G2 conquistas por
// KernelState::achievements(), G3 Runtime::FindMetadataPath (validacao e raiz de teste dentro de
// --user_data_root), G4 Runtime::FindEmbeddedMetadata (registro de teste, depois removido).
// Código de saída: 0 se todas as verificações passarem, 1 se alguma falhar.
#pragma once

#include <filesystem>
#include <functional>

namespace rex::ui {
class ImmediateDrawer;
class ImGuiDrawer;
}  // namespace rex::ui
namespace rex::input {
class InputSystem;
}  // namespace rex::input

namespace banjotooie::rexliveless {

struct CompatProbeEnv {
  std::function<void(std::function<void()>)> run_in_ui;  // executa e espera, na thread da interface
  std::function<rex::ui::ImmediateDrawer*()> drawer;     // chamar só dentro de run_in_ui
  std::filesystem::path user_data_root;
  rex::input::InputSystem* input_system = nullptr;  // o do runtime (SetBlockedCallback)
};

void SetCompatProbeDrawer(std::function<rex::ui::ImmediateDrawer*()> drawer);
std::function<rex::ui::ImmediateDrawer*()> CompatProbeDrawer();
// Missao 03 (G1): o ImGuiDrawer do app, para a sonda do ciclo de vida dos dialogos.
void SetCompatProbeImGuiDrawer(std::function<rex::ui::ImGuiDrawer*()> drawer);

int RunCompatProbe(const CompatProbeEnv& env, const std::filesystem::path& json_out);

}  // namespace banjotooie::rexliveless

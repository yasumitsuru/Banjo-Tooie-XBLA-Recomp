// Sonda do ciclo de vida do ImGuiDialog no runtime real (Missão 03, G1; código próprio).
//
// Contexto: ImGuiDialog::Draw() faz `delete this` por um ponteiro da base e o destrutor da base
// era não virtual (comportamento indefinido: o destrutor/membros do derivado nunca rodavam). A
// correção torna `~ImGuiDialog()` virtual; esta sonda prova isso no processo real, com o
// ImGuiDrawer do app e quadros de verdade, sem desenhar nada visível e sem tocar nos diálogos
// existentes (menu de PC, FPS, coletáveis, console, depuração).
//
// Como roda: chamar de uma thread de automação (NÃO da thread da interface). `run_in_ui` executa o
// callable na thread da interface e só retorna quando ele terminar (ex.: CallInUIThreadSynchronous).
// A sonda usa run_in_ui apenas para criar/fechar/apagar diálogos (o ImGuiDrawer não é thread-safe)
// e espera, do lado dela, com sleep curto e prazo de 5 s por etapa, o drawer desenhar os quadros.
//
// O que confere, em 3 ciclos de N=8 diálogos de teste (OnDraw vazio, membros com destrutor
// contável, contadores atômicos globais da sonda):
//   - 4 fecham com Close() e são apagados pelo próximo quadro do drawer (`delete this`);
//   - 4 são apagados na hora, por `delete static_cast<ImGuiDialog*>(p)`, dentro de run_in_ui;
//   - destrutores do derivado = 8 e destrutores de membro = 8 por ciclo; OnClose = 4 por ciclo
//     (delete direto não passa por OnClose); nenhum diálogo pendurado (criados == destruídos);
//   - depois de cada ciclo o drawer ainda desenha quadros (o laço não ficou com ponteiro solto).
// Um diálogo "sentinela" (próprio da sonda) conta os quadros e é fechado no final.
//
// Retorno: objeto JSON em texto, {"ok":true|false, ...detalhes}. Em build SEM a correção
// (destrutor não virtual) a sonda reporta ok=false, com destrutores do derivado = 0.
// Uma execução por vez; se uma execução anterior deixou diálogos pendurados, recusa rodar de novo.
#pragma once

#include <functional>
#include <string>

namespace rex::ui {
class ImGuiDrawer;
}  // namespace rex::ui

namespace banjotooie::rexliveless {

std::string RunDialogLifecycleProbe(
    rex::ui::ImGuiDrawer* drawer,
    const std::function<void(std::function<void()>)>& run_in_ui);

}  // namespace banjotooie::rexliveless

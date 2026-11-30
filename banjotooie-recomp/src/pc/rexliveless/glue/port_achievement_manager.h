// Gerenciador de conquistas do port Banjo-Tooie (Missão 03 do plano RexLiveless; código próprio).
//
// Implementa o contrato genérico do SDK (<rex/system/achievement_manager.h>) sobre o barramento do
// port (core/achievement_bus.h), cuja fonte da verdade é pc::achievements (conquistas.txt + tabela
// PT-BR + XDBF do jogo). O aplicativo o instala com
//   runtime()->kernel_state()->SetAchievementManager(&PortAchievementManager());
// e o remove (nullptr) no desligamento, antes de limpar o catálogo do barramento.
#pragma once

#include <rex/system/achievement_manager.h>

namespace banjotooie::rexliveless {

// Instância única do processo. Nunca é destruída (o jogo pode sair por caminhos que não rodam os
// destrutores estáticos em ordem; mesma política de AchievementBus::Instance()). Thread-safe.
rex::system::AchievementManager& PortAchievementManager();

}  // namespace banjotooie::rexliveless

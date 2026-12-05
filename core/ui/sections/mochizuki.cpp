#include "sections.h"

#include "../i18n.h"
#include "../theme.h"
#include "../widgets/widgets.h"

namespace ui {

namespace {

// The network, by its name in NVIDIA's DLL, as the OptiScaler fork and mochizuki's NR Control list them. They map
// onto MochizukiOriginalModel, MochizukiExperimental and MochizukiInt4, so an ini from before keeps its choice.
void Network(PanelSettings &s, const PanelStatus &st, bool fp16)
{
    const uint32_t m = st.mochizukiModels;
    const bool aco = s.mzAco != 0;
    const char *why[4] = {
        (m & 1u) ? nullptr : T("Needs dlssnr-amd\\dlssnr-small.bin.", "Precisa do dlssnr-amd\\dlssnr-small.bin."),
        fp16          ? T("Runs FP8 matrices, which only an RX 9000 has.", "Usa matrizes FP8, que só a RX 9000 tem.")
        : !aco        ? T("Needs ACO, below.", "Precisa do ACO, abaixo.")
        : (m & 9u) != 9u ? T("Needs dlssnr-amd\\aco\\small-optimized and the 310.9.16 model.",
                             "Precisa do dlssnr-amd\\aco\\small-optimized e do modelo 310.9.16.")
                         : nullptr,
        (m & 2u) ? nullptr : T("Needs dlssnr-amd\\dlssnr.bin.", "Precisa do dlssnr-amd\\dlssnr.bin."),
        fp16          ? T("Made for the RX 9000 only.", "Feita só para a RX 9000.")
        : !aco        ? T("Needs ACO, below.", "Precisa do ACO, abaixo.")
        : (m & 6u) != 6u ? T("Needs dlssnr-amd\\aco\\optimized and the 310.8 model.",
                             "Precisa do dlssnr-amd\\aco\\optimized e do modelo 310.8.")
                         : nullptr,
    };
    int net = s.mzInt4 ? 3 : s.mzOriginalModel ? 2 : s.mzExperimental ? 1 : 0;
    if (ImGui::Combo(T("Network", "Rede"), &net,
                     "CC_SMALL_FP8\0CC_SMALL_FP8_OPTIMIZED\0CC_SILVER_AARDWOLD\0CC_SILVER_AARDWOLD_OPTIMIZED\0"))
    {
        s.mzInt4 = net == 3 ? 1u : 0u;
        s.mzOriginalModel = net >= 2 ? 1u : 0u;
        s.mzExperimental = net == 1 ? 1u : 0u;
    }
    Help("The network NR runs. CC_SMALL_FP8: the model of 310.9.16, the default and fastest. "
         "CC_SMALL_FP8_OPTIMIZED: that model made faster by mochizuki; its picture differs somewhat. "
         "CC_SILVER_AARDWOLD: the model of 310.8. CC_SILVER_AARDWOLD_OPTIMIZED: the 310.8 model made faster, its "
         "picture very close. The two faster ones need ACO on an RX 9000; their weights are made from the installed "
         "model the first time. A change builds the other network in a few seconds while the current one keeps "
         "running.",
         "A rede que o NR roda. CC_SMALL_FP8: o modelo do 310.9.16, o padrão e o mais rápido. "
         "CC_SMALL_FP8_OPTIMIZED: esse modelo acelerado pelo mochizuki; a imagem muda um pouco. "
         "CC_SILVER_AARDWOLD: o modelo do 310.8. CC_SILVER_AARDWOLD_OPTIMIZED: o modelo 310.8 acelerado, com imagem "
         "bem próxima. As duas rápidas precisam do ACO numa RX 9000; os pesos delas são feitos do modelo instalado "
         "na primeira vez. Mudar monta a outra rede em poucos segundos enquanto a atual continua rodando.");
    if (why[net] != nullptr)
        Note(kWarn, why[net]);
    if (net == 1)
    {
        // Quality, Performance, Ultra Performance: MochizukiSmallOptimizedLayers 0, 2, 3 (1, Balanced, runs Quality)
        int level = s.mzSmallOptimizedLayers >= 3 ? 2 : s.mzSmallOptimizedLayers == 2 ? 1 : 0;
        if (ImGui::Combo(T("Optimized layers", "Camadas otimizadas"), &level,
                         T("Quality\0Performance\0Ultra Performance\0", "Qualidade\0Desempenho\0Ultra desempenho\0")))
            s.mzSmallOptimizedLayers = level == 2 ? 3 : level == 1 ? 2 : 0;
        Help("How far CC_SMALL_FP8_OPTIMIZED goes. Quality (default) as before; Performance adds fixed attention "
             "on the first block; Ultra Performance also int4 layers. The picture moves a little further from "
             "CC_SMALL_FP8's at each level. A change rebuilds the network.",
             "Até onde vai a CC_SMALL_FP8_OPTIMIZED. Qualidade (padrão) como antes; Desempenho põe atenção fixa no "
             "primeiro bloco; Ultra desempenho também camadas int4. A imagem se afasta um pouco mais da "
             "CC_SMALL_FP8 a cada nível. Mudar reconstrói a rede.");
    }
    else if (net == 3)
    {
        int level = s.mzOptimizedLayers;
        if (ImGui::Combo(T("Optimized layers", "Camadas otimizadas"), &level,
                         T("Quality\0Balanced\0Performance\0Ultra Performance\0",
                           "Qualidade\0Equilibrado\0Desempenho\0Ultra desempenho\0")))
            s.mzOptimizedLayers = level;
        Help("How far CC_SILVER_AARDWOLD_OPTIMIZED goes; every level stays close to CC_SILVER_AARDWOLD's picture. "
             "Ultra Performance (default) is the fastest. A change rebuilds the network.",
             "Até onde vai a CC_SILVER_AARDWOLD_OPTIMIZED; todo nível fica perto da imagem da CC_SILVER_AARDWOLD. "
             "Ultra desempenho (padrão) é o mais rápido. Mudar reconstrói a rede.");
    }
}

void FastPasses(PanelSettings &s)
{
    bool fast = s.mzFastPasses != 0;
    if (ImGui::Checkbox(T("Fast passes", "Passes rápidos"), &fast))
        s.mzFastPasses = fast ? 1u : 0u;
    Help("The network once a frame, its change strengthened by the method below, instead of once a pass. "
         "Feedback, Hybrid and Interleaved need motion vectors; without them Interleaved runs one plain pass.",
         "A rede uma vez por quadro, com a mudança reforçada pelo método abaixo, em vez de uma vez por passe. "
         "Feedback, Hybrid e Interleaved precisam de vetores de movimento; sem eles o Interleaved roda um passe "
         "simples.");
    if (!fast)
        return;
    int method = s.mzFastMethod;
    if (ImGui::Combo(T("Fast method", "Método rápido"), &method,
                     "Extrapolation\0Feedback\0Hybrid\0Edit strength\0Interleaved\0"))
        s.mzFastMethod = method;
    if (method != 4)
        return;
    int passes = s.mzInterleavedPasses;
    if (ImGui::SliderInt(T("Interleaved passes", "Passes do Interleaved"), &passes, 2, 8, "%d", 0))
        s.mzInterleavedPasses = passes;
    Help("The legacy passes Interleaved stands for. Each frame runs one of them in turn, each with its own "
         "history, so the cost stays one pass.",
         "Os passes normais que o Interleaved representa. Cada quadro roda um deles por vez, cada um com o "
         "próprio histórico, então o custo fica de um passe.");
    int preset = s.mzInterleavedPreset - 1;
    if (ImGui::Combo(T("Interleaved preset", "Preset do Interleaved"), &preset, "1\0" "2\0"))
        s.mzInterleavedPreset = preset + 1;
}

} // namespace

void DrawMochizuki(PanelSettings &s, const PanelStatus &st)
{
    const bool fp16 = st.mochizukiNetwork != 0;
    if (st.mochizukiNetwork == 3)
        Note(kWarn, st.mochizukiInt8 ? T("RX 6000 (experimental, INT8 network)", "RX 6000 (experimental, rede INT8)")
                                     : T("RX 6000 (experimental, FP16 network)", "RX 6000 (experimental, rede FP16)"));
    else if (fp16)
        Note(kWarn, st.mochizukiNetwork == 2 ? T("RX 7000 (experimental, FP16 network, ACO)",
                                                 "RX 7000 (experimental, rede FP16, ACO)")
                                             : T("RX 7000 (experimental, FP16 network)",
                                                 "RX 7000 (experimental, rede FP16)"));
    if (st.mochizukiModels != 0)
        Network(s, st, fp16);
    const char *level[] = {"", "Quality", "Balanced", "Performance", "Ultra Performance"};
    if (st.mochizukiExperimental >= 1 && st.mochizukiExperimental <= 4)
        ImGui::Text(T("Running CC_SMALL_FP8_OPTIMIZED, %s", "Rodando CC_SMALL_FP8_OPTIMIZED, %s"),
                    level[st.mochizukiExperimental]);
    if (st.mochizukiOptimized >= 1 && st.mochizukiOptimized <= 4)
        ImGui::Text(T("Running CC_SILVER_AARDWOLD_OPTIMIZED, %s", "Rodando CC_SILVER_AARDWOLD_OPTIMIZED, %s"),
                    level[st.mochizukiOptimized]);

    bool grade = s.mzStyleGrade != 0;
    if (ImGui::Checkbox(T("Style grade", "Grade do estilo"), &grade))
        s.mzStyleGrade = grade ? 1u : 0u;
    Help("Natural and Cinematic: the network's answer is graded afterwards, as NVIDIA's DLL does, so the two "
         "styles look apart. Off gives the picture they had before. Standard is not graded.",
         "Natural e Cinematográfico: a resposta da rede é graduada depois, como a DLL da NVIDIA faz, e os dois "
         "estilos ficam diferentes. Desligado dá a imagem de antes. O Padrão não é graduado.");
    if (grade && !fp16)
    {
        bool accel = s.mzStyleGradeAccel != 0;
        if (ImGui::Checkbox(T("Faster grade", "Grade mais rápida"), &accel))
            s.mzStyleGradeAccel = accel ? 1u : 0u;
        Help("The same grade worked out in one step instead of from its tables: a little less GPU time, the "
             "picture the same but for rounding. RX 9000 only.",
             "A mesma grade calculada num passo em vez das tabelas: um pouco menos de GPU, a mesma imagem tirando "
             "arredondamento. Só RX 9000.");
    }
    FastPasses(s);

    int fov = s.foveation;
    if (ImGui::Combo(T("Foveated NR (experimental)", "NR foveado (experimental)"), &fov,
                     T("Off\0Light\0Medium\0Strong\0Custom (ini)\0",
                       "Desligado\0Leve\0Médio\0Forte\0Personalizado (ini)\0")))
        s.foveation = fov;
    Help("The network runs on a smaller copy of the frame: full resolution in the centre, lower toward the edges, and "
         "its change is put back on the full frame, so the game's own detail stays everywhere and only the effect gets "
         "softer at the sides. NR pixels at 16:9: about 80% light, 70% medium, 45-50% strong. Each change rebuilds the "
         "network and restarts its history. Custom takes NrFoveationCentreWidth/Height, NrFoveationFalloff and "
         "NrFoveationEdge from amd-nr.ini.",
         "A rede roda numa cópia menor do quadro: resolução cheia no centro, menor para as bordas, e a mudança dela "
         "volta para o quadro inteiro, então o detalhe do próprio jogo fica em todo lugar e só o efeito fica mais "
         "suave nos lados. Pixels da rede em 16:9: cerca de 80% leve, 70% médio, 45-50% forte. Cada mudança "
         "reconstrói a rede e recomeça o histórico. Personalizado usa NrFoveationCentreWidth/Height, "
         "NrFoveationFalloff e NrFoveationEdge do amd-nr.ini.");

    bool aco = s.mzAco != 0;
    if (ImGui::Checkbox(T("ACO machine code (restart)", "Código de máquina ACO (reiniciar)"), &aco))
        s.mzAco = aco ? 1u : 0u;
    Help("Runs the network as machine code made in advance by ACO, the Linux driver's compiler: about a fifth "
         "faster, the same picture. The two OPTIMIZED networks need it. If the game crashes or the picture is "
         "wrong, turn it off. Applies when the game is started again.",
         "Roda a rede como código de máquina feito antes pelo ACO, o compilador do driver do Linux: cerca de um "
         "quinto mais rápida, a mesma imagem. As duas redes OPTIMIZED precisam dele. Se o jogo travar ou a imagem "
         "sair errada, desligue. Vale quando o jogo for aberto de novo.");
    if (st.mochizukiNetwork == 3)
    {
        bool int8 = s.mzRdna2Int8 != 0;
        if (ImGui::Checkbox(T("INT8 network (restart)", "Rede INT8 (reiniciar)"), &int8))
            s.mzRdna2Int8 = int8 ? 1u : 0u;
        Help("On the RX 6000: most of the network's products as 8-bit integer dot products, about a tenth faster "
             "than FP16. On by default. Applies when the game is started again.",
             "Na RX 6000: a maior parte das contas da rede em produtos de inteiros de 8 bits, cerca de um décimo "
             "mais rápida que FP16. Ligado por padrão. Vale quando o jogo for aberto de novo.");
    }
}

} // namespace ui

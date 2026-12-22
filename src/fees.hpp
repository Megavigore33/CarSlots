#pragma once
#include "names.hpp"

namespace gl {
// Tarifs normaux en dollars, associés aux clés des modèles de la version 1.0.2.1.
// Données de référence croisées avec les relevés WAiNK (sources dans LISEZ-MOI).
// Aucune estimation à partir du prix de revente. Les séries spéciales peuvent différer.
constexpr int defaultFee = 6000;
inline int baseFee(uint64_t model) {
    static const std::unordered_map<uint64_t, int> prices = [] {
        constexpr std::pair<const char*, int> table[] = {
        {"akane", 5250}, {"aleutian", 8150}, {"allander", 2650}, {"alvinov1", 9150},
        {"animus", 8650}, {"aphid", 900}, {"arcturus", 3250}, {"asterope2", 1650},
        {"astron", 15500}, {"avarus", 7000}, {"baller2", 10000}, {"baller8", 27600},
        {"bandito", 4750}, {"banshee", 24500}, {"bfinjection4", 4650}, {"bison", 9000},
        {"bison1800", 8250}, {"bison3800", 13500}, {"bison900", 7400}, {"blazer4", 4650},
        {"blista2", 2750}, {"bobcatxl", 7250}, {"bogan", 2150}, {"buccaneer", 9400},
        {"buffalo", 8000}, {"buffalo6", 11250}, {"burrito", 8000}, {"caracara4x4", 18500},
        {"carbonizzare", 28300}, {"carbonrs", 8750}, {"cavalcade3", 28250}, {"chavosxs", 4000},
        {"cheetah2", 32750}, {"chino", 17750}, {"cliffhanger", 9400}, {"comet7", 31250},
        {"cometretro", 34250}, {"contender", 29150}, {"coquette", 24000}, {"coquette2", 29150},
        {"coquette4", 28150}, {"crawler", 7900}, {"cypher", 23000}, {"declasse500", 14750},
        {"devanity", 21750}, {"deviant", 7400}, {"dominator", 9900}, {"dominator7", 11250},
        {"dominator9", 10750}, {"dominatorbuggy", 11000}, {"dominatorclassic", 6900}, {"dorado", 4000},
        {"double", 6250}, {"drafter", 18650}, {"dubsta", 20750}, {"elegy", 14250},
        {"emerus", 29900}, {"emperor", 5650}, {"enduro", 2400}, {"esskey", 4250},
        {"fcr", 4450}, {"feroci", 3150}, {"fr36", 3650}, {"furia", 66250},
        {"futo", 4750}, {"ganado", 6500}, {"gauntlet4", 28400}, {"gauntlet5", 23750},
        {"granger", 6400}, {"granger3600lx", 8150}, {"gresleyxt", 14500}, {"greta", 2900},
        {"grouse", 1400}, {"growler", 29450}, {"hellion", 4400}, {"hermes", 21650},
        {"hustler", 21900},
        {"impaler5", 5400}, {"impaler6", 3500}, {"infernus2", 34750}, {"intruder", 2750},
        {"italirsx", 40650}, {"jubilee", 34900}, {"jugular", 28550}, {"kamacho", 6700},
        {"landstalker2", 15500}, {"lasso", 13750}, {"lectro", 5400}, {"lowline", 4750},
        {"mambagt", 29500}, {"manana", 1450}, {"manchez", 2700}, {"marshall", 32150},
        {"meritlx", 5400}, {"mesa", 8000}, {"minivan", 6500}, {"montagne", 2650},
        {"montagnepu", 5400}, {"montagnexl", 3400}, {"neon", 24250}, {"nightblade2", 9250},
        {"nimbe", 1700}, {"outlaw", 8150}, {"paragon", 31400}, {"parkland", 10500},
        {"penumbra", 4250}, {"penumbraff", 6750}, {"phoenix", 11900}, {"picador", 9900},
        {"pmp700", 5400}, {"primo", 2250}, {"ragno", 2250}, {"raiden", 27750},
        {"rancher", 4750}, {"rebel", 6750}, {"reblagts", 19150}, {"reclaimer", 10750},
        {"reclaimerclassic", 7500}, {"riata", 11250}, {"riataclassic", 20000}, {"ruiner", 6400},
        {"rumpo", 2500}, {"sanchez", 3950}, {"sandking_4dr", 14750}, {"sandkingxt", 6300},
        {"schafter3", 10650}, {"schafters", 12150}, {"schutzen", 31750}, {"sentinelclassic2", 6000},
        {"sfb1000", 10500}, {"shifter", 7250}, {"slamvan", 17500}, {"sovereign107", 6150},
        {"speedo", 6750}, {"stallion", 10650}, {"stanier", 3400}, {"stanier55", 14500},
        {"stanierg2", 3650}, {"sugoi", 11650}, {"sultan", 5400}, {"sungrazer", 15500},
        {"tailgater2", 7650}, {"tempesta", 38750}, {"thrax", 100000}, {"toros", 29900},
        {"transgressor", 21500}, {"tulip", 9400}, {"tulip2", 8200}, {"vamos", 6000},
        {"vectre", 14750}, {"verus", 3500}, {"vigero3", 28750}, {"vitello", 43750},
        {"vivanite", 9900}, {"vstr", 14750}, {"walton", 3400}, {"willard", 7150},
        {"windsor2", 31650},
        {"woodland", 7400}, {"xls", 16000}, {"yosemite", 6250}, {"yosemite1500", 5750},
        {"youga2", 5400}, {"yougaxl", 10650}, {"zion2", 6000}, {"zombieb", 12500},
        {"zorrusso", 87400},
        };
        std::unordered_map<uint64_t, int> result;
        for (auto [name, price] : table) result.emplace(modelKey(name), price);
        return result;
    }();
    const auto it = prices.find(model);
    return it == prices.end() ? defaultFee : it->second;
}
} // namespace gl

// Token del bot e chiave di clusterAI: arrivano solo dalle variabili d'ambiente LEGGIBOT_TOKEN
// e LEGGIBOT_CHIAVE_IA e non vanno mai mostrati.
#pragma once
#include <string>
#include <vector>

namespace leggibot {

// Stringa vuota se manca. Su Windows cerca anche tra le variabili salvate dell'utente e del sistema:
// un programma avviato da una finestra già aperta riceve l'ambiente di quando quella è stata aperta.
std::string leggiToken();
// Come sopra. Vuota se manca: clusterAI la chiede solo se la sua API è aperta alla rete.
std::string leggiChiaveIa();
bool tokenValido(const std::string& token);
// Il primo valido, altrimenti il primo non vuoto. Toglie spazi e virgolette attorno.
std::string scegliToken(const std::vector<std::string>& candidati);
// La prima non vuota, ripulita. Vuota se contiene caratteri che non possono stare in un'intestazione HTTP.
std::string scegliChiave(const std::vector<std::string>& candidati);

}  // namespace leggibot

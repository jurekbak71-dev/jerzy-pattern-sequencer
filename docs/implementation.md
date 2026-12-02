# Pierwszy pionowy przekrój projektu

1. Zweryfikować ABI, punkt wejścia, transport SDK, port subskrypcyjny ALSA i granice skórek.
2. Przetestować czysty scheduler z symulowanym transportem. Dwie grupy portów, wszystkie 16 kanałów, akordy i wygaszanie.
3. Podłączyć scheduler do instrumentu VST2 bez audio. Publikować zdarzenia w ograniczonej kolejce SPSC. Wysyłać przez ALSA poza callbackiem. Zbudować i sprawdzić pakiet na SD.
4. Sprawdzić model instancji, Make Unique, Undo/Redo i walidację zapisu. Udostępnić interaktywny test gestów w przeglądarce z tym modelem.
5. Odbiór na MPC wymaga potwierdzenia routingu, czasu, edycji na ekranie, trwałości projektu i nagrania audio. Próby na hoście symulowanym służą do wykrywania błędów przed tym etapem.

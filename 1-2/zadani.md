

Příprava

Dle příkladu z github - lib-demo si vyzkoušejte použítí Makefile a make a vytvoření vlastní statické a dynamické knihovny.

Při používání knihoven používejte striktně správnou konvenci jmen: libNAME.a či libNAME.so, kde jméno knihovny je NAME,
zbytek je povinná konvence. Pro připojování knihovny používejte pro g++ jen přepínače -lNAME a -L. Další volby nejsou nutné, nehledejte hloupé rady.

Sestavujte programy s pomocí Makefile.

    Vytvořte si program gennum M N která bude generovat náhodná čísla. Těchto čísel bude na každém řádku různý počet čísel <1-M> a na konci řádku bude součet těchto čísel. Čísla dvou až čtyřciferná. Řádků bude N. Výpis bude na stdout.

    Funkce pro generování čísel bude v samostatném zdrojovém kódu a následně ve statické knihovně.

    Program si rozšiřte o volbu -f, která si vynutí generování desetinných čísel. Za celé číslo se přidá jen .00, aby se v součtu neprojevovaly nepřesnosti.

    Druhá funkce bude v dalším souboru a stejné statické knihovně.

    Vytvořte si program vernum, který bude načítat ze stdin data z předchozího příkladu a bude kontrolovat součet čísel na řádku. Kontrola musí být pro všechny řádky.

    Funkce pro kontrolu celých čísel bude v samostatném souboru a ze souboru vytvořte dynamickou knihovnu.

    V jiném adresáři vytvořte nový soubor s funkcí pro kontrolu desetinných čísel a opět i dynamickou knihovnu.

    V obou adresářích se musí dynamická knihovna jmenovat stejně a stejný musí být i název funkce, která se bude volat z hlavního programu.

    Funkcionalitu obou knihoven ověřte s pomocí nastavení LD_LIBRARY_PATH do různých adresářů a pro oba typy dat.

    Test:

    ./gennum M N > inty.txt
    ./gennum M N -f > floaty.txt
    export LD_LIBRARY_PATH=dir1
    ./vernum < inty.txt
    ./vernum < floaty.txt
    export LD_LIBRARY_PATH=dir2
    ./vernum < inty.txt
    ./vernum < floaty.txt

    Verze knihovny pro celá čísla by neměla zafungovat pro desetinná čísla, protože je nedokáže korektně načíst.



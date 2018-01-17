
# Komplexní testy 6lowpan
Testování si klade za cíl určit reálné limity sítě budované pomocí technologie 6lowpan na zařízeních IODA. 

První část testování má určit, jaké jsou softwarové limity sítě - především z hlediska využití paměti vzhledem k velikosti a topologii sítě.

Druhá část testování si dále klade za cíl určit rádiové limity tj. maximální vzdálenost dvou uzlů.
## Paměťové nároky
### Metodika
Funkcionalita 6lowpan má na zařízení typu border router i klasický router vlastní vyhrazený paměťový prostor. Ten je typu heap a příslušné API umožňuje získat následující informace:

- heap size (přidělený paměťový prostor)
- heap reserved (aktuální využití paměťového prostoru)
- heap reserved max (nejvyšší rezervovaná hodnota)
- alloc fails (počet chyb alokace - nastane, pokud by heap reserved mělo být vyšší než heap size)

Je tedy nutné volit heap size tak, aby po celou dobu testování bylo alloc fails nulové, čímž nebudou výsledky zkresleny.

Průběh testování byl následující:

1) zapne se border router zařízení a počká se na jeho inicializaci; po ustálení hodnoty heap reserved je tato hodnota společně s heap reserved max odečtena
2) k síti se připojí zařízení typu router; po ustálení hodnoty heap reserved na všech zařízeních v síti se odečtou hodnoty heap reserved a heap reserved max ze všech uzlů v síti
3) bod 2 se opakuje pro všechna zařízení

### Výsledky
#### Topologie 1
```mermaid
graph RL
A((BR)) --- B((R1))
A --- C((R2))
D((R3)) --- A
E((R4)) --- A
```
Zařízení se připojují dle indexů (nejdříve BR; poté BR + R1; poté BR + R1 + R2;...). V této konfiguraci se všechna zařízení připojují přímo k border routeru. Jednotlivé statistiky jsou uvedeny v následujících tabulkách:

**Heap reserved**
|stav/uzel|BR|R1|R2|R3|R4|
|---|---|----|----|----|----|
|pouze BR|11256|-|-|-|-|
|BR + 1x Router|12016|8948|-|-|-|
|BR + 2x Router|12636|9264|9264|-|-|
|BR + 3x Router|13256|9564|9560|9496|-|
|BR + 4x Router|13876|9788|9776|9712|9712|


**Heap reserved max**
|stav/uzel|BR|R1|R2|R3|R4|
|---|---|----|----|----|----|
|pouze BR|11720|-|-|-|-|
|BR + 1x Router|13120|10940|-|-|-|
|BR + 2x Router|14108|11012|11224|-|-|
|BR + 3x Router|14740|11012|11224|11476|-|
|BR + 4x Router|15384|11060|11224|11476|11528|

Ze statistik je patrné, že klidový stav heap na BR se s prvním zařízením zvýší o 760 B a poté s každým dalším o 620 B. 
Dále je patrný nárůst využití heap v závislosti na velikosti sítě  u zařízení typu router. Nárůst je v rozsahu 216 až 316 B a zdá se být stejný u všech prvků sítě.
#### Topologie 2
```mermaid
graph RL
A((BR)) --- B((R1))
B --- C((R2))
D((R3)) --- A
E((R4)) --- A
```
V této konfiguraci se připojí nejdříve R1 přímo k BR a poté se prostřednictvím R1 připojí do sítě R2. Poté se R3 a R4 se připojují přímo k BR.

**Heap reserved**
|stav/uzel|BR|R1 (meshující)|R2 (na meshi)|R3|R4|
|---|---|----|----|----|----|
|pouze BR|11256|-|-|-|-|
|BR + 1x Router|12016|8796|-|-|-|
|BR + 2x Router|12428|9200|8976|-|-|
|BR + 3x Router|13048|9496|8976|9128|-|
|BR + 4x Router|13648|9728|8976|9576|9928|


**Heap reserved max**
|stav/uzel|BR|R1 (meshující)|R2 (na meshi)|R3|R4|
|---|---|----|----|----|----|
|pouze BR|11720|-|-|-|-|
|BR + 1x Router|13344|11020|-|-|-|
|BR + 2x Router|14012|11020|10920|-|-|
|BR + 3x Router|14616|11168|10920|11072|-|
|BR + 4x Router|15232|11468|10940|11524|11224|

Naměřené statistiky potvrzují, že se heap na BR se s prvním zařízením zvýší o 760 B a poté s každým dalším o 620 B. Pouze v případě, že je zařízení připojeno prostřednictvím jiného routeru, je toto zvýšení pouze 412 B.

Zařízení R2 se zdá být absolutně neovlivněné připojením R3 a R4 na vyšší úrovni.

Připojením R2 prostřednictvím R1 je zvýšeno využití heap o 404 B na nadřezeném prvku (R1). 

#### Topologie 3
```mermaid
graph RL
A((BR)) --- B((R1))
B --- C((R3))
D((R2)) --- A
E((R4)) --- A
```
Jedná se o obdobný případ jako topologie 2, je zde ovšem prohozeno pořadí. Nejdříve se připojí dva routery k BR, poté se připojí router R3 prostřednictvím R1 a na závěr se připojí router přímo k BR.

**Heap reserved**
 |stav/uzel|BR|R1|R2|R3|R4| 
 |---|---|----|----|----|----|
 |pouze BR|11256|-|-|-|-| 
 |BR + 1x Router|12016|8796|-|-|-| 
 |BR + 2x Router|12636|9112|9100|-|-| 
 |BR + 3x Router|13048|9496|9264|8812|-| 
 |BR + 4x Router|13596|9880|9496|8992|9360| 
 
**Heap reserved max**
 |stav/uzel|BR|R1|R2|R3|R4| 
  |---|---|----|----|----|----|
 |pouze BR|11720|-|-|-|-| 
 |BR + 1x Router|13488|11020|-|-|-| 
 |BR + 2x Router|14220|11020|11224|-|-| 
 |BR + 3x Router|14424|11316|11224|10936|-| 
 |BR + 4x Router|15080|12408|11224|12476|11224| 

### Závěr
Připojení prvního zařízení přímo k BR zvýší využití heap o 760 B, každé další o 620 B. Z hlediska BR připojení dalšího zařízení do sítě prostřednictvím nějakého jiného prvku se jedná o navýšení cca o 420 B.

Pokud router poskytuje připojení nějakému jinému routeru, jeho přítomnost zvýší využití heap nadřazeného prvku o cca 400 B. Tento podřazený prvek je velmi málo ovlivněn počtem zařízení na nadřazené úrovni (nárůst 0 až 150 B). Totéž platí i naopak.

## Radiový dosah
### Metodika
Pro posouzení rádiového dosahu je vhodné vzít v úvahu chybovost komunikačního kanálu. Chybovost stoupá se vzrůstající vzdáleností - lze tedy určit maximální vzdálenost, při níž bude ještě chybovost akceptovatelná.  

Test je navržen za následujících podmínek:

- vysílací výkon je konstantní 11 dBm
- délka testovací zprávy je konstantní 4 B
- testování probíhá ve volném prostoru
- transportní protokol je UDP

Průběh testu je na následujícím diagramu:
```mermaid
sequenceDiagram
    participant BR
    participant R
    BR->>R: 0
    Note left of BR: tries++
    R->>BR: 0
    Note left of BR: ok++
    BR->>R: 1
    Note left of BR: tries++
    R->>BR: 1
    Note left of BR: ok++
	BR-xR: 2
	Note left of BR: tries++
    Note left of BR: response timeout, errors++, use next number
    BR->>R: 3
    Note left of BR: tries++
    R->>BR: 3
    Note left of BR: ok++

```
Border router posílá zprávy označené pořadovým číslem. Router se chová jako odpovídač (odešle zpět přijatou zprávu). Pokud BR v daném časovém limitu obdrží tuto zprávu zpět, označí tento pokus za úspěšný, pokud toto potvrzení nepřijde, při přenosu pravděpodobně nastala chyba a je pokus označen za úspěšný.

Je navrženo, aby test probíhal na vzorku 1000 paketů (tj. minimální chybovost 1E-3). Pro každou měřenou vzdálenost bude zjištěna příslušná chybovost.
### Výsledky
### Závěr
## Závěr
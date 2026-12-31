@page home | mfox | Accueil

# Documentation de mfox

mfox est un langage **généraliste**, **compilé en code natif** (via LLVM), à **typage statique**, **orienté objet**, avec une mémoire gérée par **comptage de références** et un **détecteur de cycles**. Il a la lisibilité de Python, la sûreté de Swift et de Rust, et produit un exécutable autonome comme un programme C.

```mfox run
import io;

class Joueur {
    nom: str;
    vie: int = 100;

    def __init__(self, nom: str) {
        self.nom = nom;
    }
}

def main() {
    equipe := [Joueur("Ayla"), Joueur("Bran")];
    for (j in equipe) {
        io.print(f"{j.nom:<6} {j.vie:>3} PV");
    }
}
```

```out
Ayla   100 PV
Bran   100 PV
```

Cette documentation correspond à la **version 1.3.0** du langage. Elle a trois parties :

- **Le guide** : apprendre mfox chapitre par chapitre, avec des programmes complets. Commencez par [Installer et lancer](#getting-started).
- **La référence** : les règles exactes du langage, pour vérifier un détail.
- **La bibliothèque standard** : chaque module, chaque fonction.

Chaque programme complet de cette documentation (ceux suivis d'une sortie) a été compilé et lancé avec mfox 1.3.0, et sa sortie est celle qui est affichée.

## Les idées du langage

- **Ce qui peut échouer se voit dans le type.** Une valeur qui peut manquer s'écrit `T?`, un résultat qui peut échouer `T!`, et le compilateur oblige à traiter les deux cas.
- **Une seule façon de faire chaque chose**, et c'est la plus simple à écrire : `str(x)` pour obtenir du texte, `f"…"` pour en composer, `for (x in t)` pour parcourir.
- **Familier pour qui connaît Python ou C** : `def`, `self`, `__init__`, `x: int`, des accolades et des points-virgules.
- **Les bugs s'arrêtent net.** Un indice hors limites, une division par zéro ou un dépassement d'entier arrêtent le programme avec la ligne fautive, au lieu de continuer avec une valeur fausse.

@page getting-started | Guide | 1. Installer et lancer

# Installer et lancer

## Installer

Il faut `clang` (version 17 ou plus récente) et `make`. Depuis le dépôt de mfox :

```sh
cd compiler
make            # construit le compilateur
make install    # l'installe dans ~/.local, sans sudo
mfox --version  # mfox 1.3.0
```

`make install` met la commande `mfox` dans `~/.local/bin`, et sa bibliothèque dans `~/.local/lib/mfox`. Si `~/.local/bin` n'est pas dans votre `PATH`, ajoutez la ligne `export PATH="$HOME/.local/bin:$PATH"` à `~/.bashrc`. Pour désinstaller : `make uninstall`, depuis le même dossier.

## Sous Windows

mfox fonctionne sous Linux. Sous Windows 10 ou 11, sur un PC x86-64, utilisez WSL (le sous-système Windows pour Linux), qui fait tourner un vrai Linux dans Windows. Sur un PC Windows à processeur ARM, WSL fait tourner un Linux aarch64, que mfox ne gère pas.

1. Dans PowerShell, ouvert en administrateur : `wsl --install`, puis redémarrez. Cela installe Ubuntu (24.04 ou plus récent : son `clang` est assez récent).
2. Ouvrez Ubuntu depuis le menu Démarrer, et installez les outils : `sudo apt update && sudo apt install clang make git`.
3. Dans Ubuntu, clonez le dépôt (`git clone https://github.com/maximegg/mfox.git`), puis suivez les étapes ci-dessus.

Gardez vos projets dans les fichiers de Linux (`~/…`), et pas dans `/mnt/c/…`, où la compilation est beaucoup plus lente. Pour VS Code, installez l'extension WSL de Microsoft, ouvrez votre dossier depuis Ubuntu avec `code .`, puis installez l'extension mfox dans WSL.

Les programmes que mfox construit sont des programmes Linux : ils tournent dans WSL, et les programmes graphiques (raylib, par exemple) ouvrent une fenêtre grâce à WSLg sur les versions récentes de Windows. Une version native pour Windows pourra venir plus tard.

## Un premier programme

Écrivez ce texte dans un fichier `bonjour.mfox` :

```mfox run
import io;

def main() {
    io.print("Bonjour, monde !");
}
```

```out
Bonjour, monde !
```

Puis lancez-le :

```sh
mfox run bonjour.mfox       # compile et lance
mfox build bonjour.mfox     # produit l'exécutable ./bonjour
```

- `import io;` donne accès au module `io` (entrées et sorties) ; ses fonctions s'écrivent avec le préfixe : `io.print`.
- Le programme commence par la fonction `main`. Chaque instruction finit par `;`.
- `main` peut retourner un `int`, qui devient le **code de sortie** du programme : `def main() -> int { … return 0; }`.
- Les formes permises : `def main()` (code 0), `def main() -> int`, `def main() -> Null!` et `def main() -> int!` (pour utiliser `try` directement ; une erreur non traitée est affichée et donne le code 1). `main` ne prend **jamais** de paramètre (les arguments viennent de `os.args()`) et n'est pas générique. Le programme commence par le `main` du fichier donné à `mfox run` ou `mfox build`.

## Les messages du compilateur

Le compilateur vérifie beaucoup de choses avant de produire quoi que ce soit. Ses messages sont en anglais, et montrent la ligne fautive :

```text
error: 'nom' is not declared
 --> bonjour.mfox:4:14
  |
4 |     io.print(nom);
  |              ^^^
```

`mfox check bonjour.mfox` vérifie le fichier sans rien produire. Avec `--strict`, les avertissements deviennent des erreurs : c'est le bon réglage pour un programme fini.

## Les arguments de la ligne de commande

```mfox run
import io;
import os;

def main() {
    args := os.args();
    io.print(f"{args.len} argument(s)");
}
```

```out
1 argument(s)
```

`os.args()[0]` est le nom du programme. Avec `mfox run prog.mfox -- a b`, le programme reçoit en plus `a` et `b`.

@page basics | Guide | 2. Variables et types

# Variables et types

## Déclarer une variable

```mfox run
import io;

def main() {
    vie: int = 100;          // le type est écrit
    nom := "Ayla";           // le type est déduit : str
    total := 0.0;            // float (écrire 0 donnerait un int)
    vie = vie - 30;          // réaffectation
    vie += 5;                // aussi -=, *=, /=, %=
    io.print(f"{nom} : {vie} PV, total {total}");
}
```

```out
Ayla : 75 PV, total 0.0
```

- `nom: type = valeur` déclare avec un type écrit ; `nom := valeur` prend exactement le type de la valeur. Il n'y a pas de `let` ni de `var`.
- Une variable peut être déclarée **sans valeur**, si elle en reçoit une sur tous les chemins avant d'être lue. Le compilateur le vérifie.
- Il est **interdit de masquer** une variable : déclarer `vie` dans un bloc alors qu'une `vie` existe autour est une erreur. On ne modifie donc jamais une copie en croyant modifier l'originale.
- Les constantes s'écrivent `const VIE_MAX: int = 100;` et sont remplacées par leur valeur à la compilation.

## Les types de base

| Type | Contenu | Exemples |
|---|---|---|
| `int` | entier signé sur 64 bits | `42`, `-7`, `1_000_000`, `0xFF` |
| `float` | nombre à virgule (64 bits) | `3.14`, `2.5e-3` |
| `bool` | vrai ou faux | `true`, `false` |
| `char` | un caractère Unicode | `'a'`, `'é'`, `'\n'`, `'\u{1F600}'` |
| `byte` | octet de 0 à 255 | `byte(65)` |
| `i32`, `u32`, `f32` | types de taille fixe, 32 bits : pour le C, ou pour gagner de la mémoire (voir [Types](#ref-types)) | `x: f32 = 1.5` |
| `str` | texte UTF-8, immuable | `"Bonjour\n"` |

Les types de base (`int`, `float`, `bool`, `char`, `byte`) sont **copiés** quand on les affecte. Les `str`, les tableaux, les dictionnaires et les objets sont des **références** : une affectation copie la référence, pas le contenu.

## Aucune conversion implicite

mfox ne convertit jamais un type en un autre sans qu'on le demande :

```mfox run
import io;

def main() {
    n := 7;
    x := 2.5;
    // n + x est refusé : int et float ne se mélangent pas
    somme := float(n) + x;
    io.print(somme);
    io.print(int(3.9));         // int(...) tronque
    io.print("valeur : " + str(n));  // "a" + 5 est refusé
}
```

```out
9.5
3
valeur : 7
```

- `float(n)`, `int(x)` et `str(x)` ne peuvent pas échouer.
- Les conversions qui peuvent échouer retournent un `T!` (voir [Erreurs](#errors)) : `"42".to_int()` donne un `int!`.

## Les calculs

```mfox run
import io;

def main() {
    io.print(7 / 2);       // division entière : tronque
    io.print(-7 / 2);      // vers zéro
    io.print(-7 % 2);      // le reste a le signe de gauche
    io.print(7.0 / 2.0);
    io.print(0.1 + 0.2);
    io.print(1 << 10);
}
```

```out
3
-3
-1
3.5
0.30000000000000004
1024
```

- Les **entiers paniquent** au lieu de donner un résultat faux : division par zéro, dépassement (`int` trop grand), décalage négatif ou trop grand. Le programme s'arrête avec la ligne fautive et le code de sortie 101.
- Les **`float` ne paniquent jamais** : `1.0 / 0.0` donne l'infini, `0.0 / 0.0` donne `nan` (norme IEEE 754).
- ⚠️ `-7 % 2` vaut `-1`, comme en C, Rust ou Java (en Python, `1`). Pour tester qu'un nombre est impair : `x % 2 != 0`.
- Il n'y a **pas de `++` ni de `--`** : on écrit `i += 1`.
- Pour un calcul qui **peut** déborder sans que ce soit un bug : `a.checked_add(b)`, `checked_sub`, `checked_mul`, `checked_div`, `a.checked_neg()`, `a.checked_abs()` rendent un `int?`, `null` en cas de dépassement (ou de division par zéro). Les bornes sont `math.INT_MIN` et `math.INT_MAX`.

```mfox run
import io;
import math;

def main() {
    io.print((40).checked_add(2) ?? -1);
    io.print(math.INT_MAX.checked_add(1) ?? -1);       // déborde : null
    io.print(math.INT_MIN.checked_div(-1) ?? -1);      // déborde aussi
    if (n := (7).checked_div(0)) {
        io.print(n);
    } else {
        io.print("division impossible");
    }
}
```

```out
42
-1
-1
division impossible
```

@page control-flow | Guide | 3. Conditions et boucles

# Conditions et boucles

## if et else

```mfox run
import io;

def main() {
    vie := 15;
    if (vie <= 0) {
        io.print("perdu");
    } else if (vie < 20) {
        io.print("attention");
    } else {
        io.print("ok");
    }
    if (vie > 10) io.print("une seule instruction : accolades facultatives");
}
```

```out
attention
une seule instruction : accolades facultatives
```

- La condition est entre parenthèses et doit être un `bool` : `if (n)` est refusé, on écrit `if (n != 0)`.
- Sans accolades, le corps est **une seule instruction simple** (un appel, une affectation, `return`, `break`, `continue`), sur la même ligne ou la suivante. Une ligne mal indentée qui *semble* faire partie du `if` est refusée.

## if comme expression

```mfox run
import io;

def main() {
    vie := 0;
    etat := if (vie > 0) "vivant" else "mort";
    signe := if (vie < 0) -1 else if (vie == 0) 0 else 1;
    io.print(f"{etat} {signe}");
}
```

```out
mort 0
```

Le `else` est obligatoire. Il n'y a pas d'opérateur `c ? a : b`.

## while

```mfox run
import io;

def main() {
    n := 27;
    etapes := 0;
    while (n != 1) {
        n = if (n % 2 == 0) n / 2 else 3 * n + 1;
        etapes += 1;
    }
    io.print(f"{etapes} étapes");
}
```

```out
111 étapes
```

## for

La boucle de parcours est la forme courante :

```mfox run
import io;

def main() {
    noms := ["Ayla", "Bran", "Cyd"];
    for (nom in noms) io.print(nom);
    for (k, nom in noms) io.print(f"{k}: {nom}");     // indice et élément
    for (k in 0..3) io.write(f"{k} ");                 // 0, 1, 2
    for (k in 1..=3) io.write(f"{k} ");                // 1, 2, 3
    for (c in 'a'..='e') io.write(str(c));
    io.print("");
}
```

```out
Ayla
Bran
Cyd
0: Ayla
1: Bran
2: Cyd
0 1 2 1 2 3 abcde
```

- `a..b` va de `a` à `b - 1` ; `a..=b` inclut `b`. Les bornes sont des `int` ou des `char`.
- On parcourt un tableau, un dictionnaire (`for (cle, valeur in d)`), un intervalle, les caractères ou les octets d'une chaîne (`for (c in s.chars())`, `for (b in s.bytes())`), les lignes d'un fichier (voir [Fichiers](#files)), ou tout objet `Iterable` (voir [Interfaces et génériques](#interfaces)).
- Une chaîne ne se parcourt pas directement : `"été"` a 3 caractères mais 5 octets, et le compilateur refuse l'ambiguïté en proposant `s.chars()` ou `s.bytes()`.
- Ajouter ou retirer des éléments pendant le parcours **panique** (`modified during the loop`). Modifier une case avec `t[k] = …` reste permis.

La forme du C existe aussi : `for (i := 0; i < 10; i += 1) { … }`.

`break` sort de la boucle, `continue` passe au tour suivant.

## Déclarer dans la condition

`if (x := expr)` et `while (x := expr)` acceptent une valeur qui peut être `null` : le bloc s'exécute seulement si elle ne l'est pas, et `x` y est une vraie valeur. C'est expliqué au chapitre [null](#null).

@page functions | Guide | 4. Fonctions et lambdas

# Fonctions et lambdas

## Déclarer une fonction

```mfox run
import io;

def carre(x: int) -> int {
    return x * x;
}

def saluer(nom: str) {              // sans flèche : ne retourne rien
    io.print(f"Salut {nom}");
}

def divmod(a: int, b: int) -> (q: int, r: int) {
    return (a / b, a % b);          // plusieurs résultats : un tuple nommé
}

def main() {
    io.print(carre(9));
    saluer("Ayla");
    q, r := divmod(17, 5);
    io.print(f"{q} reste {r}");
}
```

```out
81
Salut Ayla
3 reste 2
```

- Les paramètres s'écrivent `nom: type` et ne peuvent pas être réaffectés dans le corps.
- Sans `-> T`, la fonction ne retourne rien (son type de retour est `Null`).
- Tous les chemins d'une fonction qui retourne une valeur doivent finir par `return` : le compilateur le vérifie.

## Valeurs par défaut et arguments nommés

```mfox run
import io;
import random;

enum Align { Left, Right }

def banner(text: str, width: int = 12, fill: char = '.', align: Align = Align.Left) -> str {
    pad := str(fill) * (width - text.len);
    return if (align == Align.Left) text + pad else pad + text;
}

def tagged(name: str, tags: str[] = []) -> str[] {
    tags.push(name);                // [] est un tableau neuf à chaque appel
    return tags;
}

def main() {
    io.print(banner("menu"));
    io.print(banner("menu", 8));
    io.print(banner("menu", fill: '-', align: Align.Right));
    io.print(tagged("a"));
    io.print(tagged("b"));
    roll := random.int_between(low: 1, high: 6);
    io.print(roll >= 1 && roll <= 6);
}
```

```out
menu........
menu....
--------menu
["a"]
["b"]
true
```

- Un paramètre qui a une valeur par défaut s'écrit `nom: type = valeur` ; ces paramètres viennent après les autres.
- Une valeur par défaut est un littéral, une constante, une valeur d'énumération, `null`, `[]` ou `{}` : ni calcul, ni appel, ni autre paramètre. Pour une valeur calculée à l'appel, on prend un `T?` dont la valeur par défaut est `null`, et on la calcule dans le corps.
- Elle est évaluée à chaque appel, dans le module de la fonction : `[]` est un tableau neuf à chaque fois, et une constante `static` de ce module convient même là où l'appelant ne la voit pas.
- Les arguments nommés viennent après les positionnels, dans l'ordre des paramètres, chacun une fois ; un paramètre qui a une valeur par défaut peut être sauté. Un nom inconnu est une erreur, et la note donne les paramètres.
- Un appel nommé suit les noms du type de la variable : sur un `Shape`, ceux de `Shape.area`, même si l'objet est un `Square`. Une redéfinition garde les valeurs par défaut de la méthode qu'elle redéfinit et ne les réécrit pas ; avec `--strict`, renommer un paramètre dans une redéfinition est signalé.
- Un appel par une valeur de fonction ne prend ni nom ni valeur par défaut (un type de fonction ne nomme pas ses paramètres) ; une lambda ou une fonction imbriquée n'a pas de valeur par défaut. Les méthodes des types de base (`s.find`, `t.push`…) et les conversions (`int(…)`) prennent leurs arguments par position.

## Les fonctions sont des valeurs

```mfox run
import io;

type Transfo = (int) -> int;

def double(x: int) -> int { return x * 2; }

def appliquer(t: int[], f: Transfo) -> int[] {
    sortie: int[] = [];
    for (x in t) sortie.push(f(x));
    return sortie;
}

def main() {
    io.print(appliquer([1, 2, 3], double));
    io.print(appliquer([1, 2, 3], def(x) => x + 10));
}
```

```out
[2, 4, 6]
[11, 12, 13]
```

- Un type de fonction s'écrit toujours avec une flèche : `(A, B) -> R`, et `(A) -> Null` pour une fonction qui ne rend rien. Un alias (`type Transfo = …`) lui donne un nom.
- Pour une fonction optionnelle ou un tableau de fonctions, on met le type de fonction entre parenthèses : `(() -> int)?`, `((int, int) -> int)[]`. Les parenthèses ne groupent **que** un type de fonction : `(int)?` est refusé.
- Les méthodes ne sont pas des valeurs : on écrit `def(x) => objet.methode(x)`.

## Les lambdas

```mfox run
import io;

def main() {
    seuil := 10;
    grand := def(x: int) -> bool { return x > seuil; };   // forme bloc
    triple := def(x: int) => x * 3;                       // forme expression
    io.print(f"{grand(12)} {triple(4)}");

    compteur := [0];                                      // état partagé modifiable
    inc := def() { compteur[0] += 1; };
    inc();
    inc();
    io.print(compteur[0]);
}
```

```out
true 12
2
```

- Une lambda commence par `def`. Ses paramètres sont **tous typés, ou aucun** : sans types, tout vient du type attendu (`appliquer(t, def(x) => x + 10)`).
- Une lambda **capture** les variables qu'elle utilise, à condition qu'elles ne soient **jamais réaffectées**. Pour un état partagé qui change, on capture un objet ou un tableau et on modifie son contenu, comme `compteur[0]` ci-dessus.
- Une fonction peut aussi être déclarée dans une autre (`def aide(…) { … }` dans un corps) : mêmes règles de capture.

@page collections | Guide | 5. Tableaux, dictionnaires, tuples

# Tableaux, dictionnaires, tuples

## Tableaux

```mfox run
import io;

def main() {
    t := [3, 1, 2];
    t.push(5);
    t.sort(def(a: int, b: int) => a < b);
    io.print(t);
    io.print(f"{t.len} cases, la première vaut {t[0]}");
    io.print(t[1..3]);          // tranche : une copie
    io.print(t.contains(5));
    vide: str[] = [];
    zeros := [0] * 4;
    io.print(f"{vide} {zeros}");
}
```

```out
[1, 2, 3, 5]
4 cases, la première vaut 1
[2, 3]
true
[] [0, 0, 0, 0]
```

- Le type d'un tableau de `T` s'écrit `T[]`. Les cases d'un tableau ont toutes le même type.
- `t[i]` hors des limites **panique**. `t.find(x)` donne la position (`int?`), `t.contains(x)` dit si `x` est présent.
- Les méthodes : `push`, `pop`, `insert`, `remove`, `clear`, `extend`, `sort`, `reverse`, `contains`, `find` (détails dans [Tableaux et dictionnaires](#std-collections)).
- `==` compare le **contenu** : `[1, 2] == [1, 2]` est vrai.
- ⚠️ `[[0] * 8] * 8` donnerait 8 fois **le même** tableau (le compilateur avertit). Pour une grille : `array.generate(8, def(k: int) => [0] * 8)`.

## Dictionnaires

```mfox run
import io;

def main() {
    ages := {"Ayla": 31, "Bran": 27};
    ages["Cyd"] = 40;                     // ajouter ou remplacer
    io.print(ages["Ayla"]);          // panique si la clé manque
    io.print(ages.get("Zed") ?? -1); // get : null si la clé manque
    for (nom, age in ages) io.print(f"{nom} a {age} ans");
    io.print(ages.contains("Bran"));
    io.print(ages);
}
```

```out
31
-1
Ayla a 31 ans
Bran a 27 ans
Cyd a 40 ans
true
{"Ayla": 31, "Bran": 27, "Cyd": 40}
```

- Le type s'écrit `{K: V}`. Les clés gardent leur **ordre d'insertion**.
- `d[k]` donne la valeur directement et panique si la clé manque ; `d.get(k)` donne un `V?` à vérifier.
- Les clés doivent être `Hashable` : `int`, `str`, `char`, `bool`, `byte`, les énumérations, les tuples de clés, et les classes qui implémentent `Hashable`. Un tableau ne peut jamais être une clé.
- Le hachage a une clé tirée au hasard au démarrage du programme (SipHash) : qui envoie les clés (un document JSON, les lignes d'une connexion) ne peut pas choisir des clés qui se heurtent toutes. `s.__hash__()` d'une `str` change donc d'une exécution à l'autre ; l'ordre d'un dictionnaire, lui, ne change pas : c'est l'ordre d'insertion.
- Le `__eq__` et le `__hash__` d'une clé ne doivent pas modifier le dictionnaire qu'on consulte (par une variable globale) : le programme panique, `the dictionary was modified during a lookup, by the __eq__ of one of its keys` (ou `by the __hash__`). Le `__hash__` de chaque clé est aussi appelé quand le dictionnaire grandit.
- De même, pendant qu'un dictionnaire est converti en texte (`str(d)`, `io.print(d)`, `f"{d}"`), le `__str__` d'une clé ou d'une valeur ne doit pas ajouter ni retirer de clé (ni appeler `clear()`) : le programme panique, `the dictionary was modified while it was converted to text`, comme dans une boucle `for (k, v in d)`.

## Tuples nommés

Pour garder quelques valeurs ensemble sans écrire de classe :

```mfox run
import io;
import math;

def bornes(t: int[]) -> (min: int, max: int) {
    lo := t[0];
    hi := t[0];
    for (x in t) {
        lo = math.min(lo, x);
        hi = math.max(hi, x);
    }
    return (lo, hi);
}

def main() {
    b := bornes([4, 9, 1, 7]);
    io.print(f"de {b.min} à {b.max}");
    lo, hi := bornes([5, 2]);              // déstructuration
    io.print((min: lo, max: hi));
    a := 1;
    c := 2;
    a, c = (c, a);                         // échange
    io.print(f"{a} {c}");
}
```

```out
de 1 à 9
(min: 2, max: 5)
2 1
```

- Un tuple a au moins deux champs, tous nommés. C'est une **valeur** (copiée comme un `int`).
- `a, b := f();` déclare de nouvelles variables ; `a, b = …;` affecte des cibles existantes : variables, champs (`p.x`), cases (`t[i]`, `d[k]`) ou champs de tuple (`v.x`). `_` ignore un champ.
- Un champ se lit par son nom : `t.0` est refusé, et le message donne le nom du champ.
- Vous pouvez affecter un champ (`v.x = 5.0;`, `+=` aussi) quand le tuple est tenu par une variable, un champ, une case ou la valeur d'une clé : seul ce tuple change, une copie garde sa valeur. Un paramètre, la variable d'une boucle `for (… in …)`, une variable capturée, une vue `readonly` et le résultat d'un appel sont refusés : copiez d'abord la valeur dans une variable locale.

```mfox run
import io;

type V = (x: float, y: float);

class Fox {
    at: V = (x: 0.0, y: 0.0);

    def jump(self) {
        self.at.y = 2.0;                   // seul le champ de ce renard change
        self.at.x += 0.5;
    }
}

def main() {
    v: V = (x: 1.0, y: 2.0);
    w := v;                                // une copie
    v.x = 5.0;
    io.print(f"{v} {w}");
    f := Fox();
    f.jump();
    io.print(f.at);
    t: V[] = [(x: 1.0, y: 1.0)];
    t[0].y *= 3.0;
    io.print(t);
}
```

```out
(x: 5.0, y: 2.0) (x: 1.0, y: 2.0)
(x: 0.5, y: 2.0)
[(x: 1.0, y: 3.0)]
```

```mfox run
import io;

def main() {
    t := [1, 2, 3];
    t[0], t[2] = (t[2], t[0]);             // échange de deux cases
    io.print(t);
    u := [0, 0];
    i := 0;
    i, u[i] = (1, 5);                      // u[i] utilise l'ancien i
    io.print(u);
}
```

```out
[3, 2, 1]
[5, 0]
```

- L'ordre est fixe : d'abord tout le côté droit, puis les cibles de gauche à droite (objets et indices lus **avant** toute affectation), puis les écritures. ⚠️ En Python, `i, u[i] = 1, 5` donnerait `[0, 5]`.

## Vues en lecture seule : readonly

Une méthode qui rend un champ privé `str[]` donne le tableau lui-même : l'appelant pourrait le vider. `readonly T[]` (ou `readonly {K: V}`) donne une **vue** : on peut lire, pas modifier, et rien n'est copié.

```mfox run
import io;

class Compte {
    __journal: str[] = [];

    def ajouter(self, ligne: str) { self.__journal.push(ligne); }

    def journal(self) -> readonly str[] { return self.__journal; }   // aucune copie
}

def main() {
    c := Compte();
    c.ajouter("dépôt 100");
    vue := c.journal();
    c.ajouter("retrait 40");                // le propriétaire peut toujours modifier
    io.print(f"{vue.len} lignes : {vue}");  // la vue voit le changement

    mien := c.journal().copy();             // une copie qu'on peut modifier
    mien.push("note");
    io.print(f"{mien.len} dans la copie, {c.journal().len} dans le compte");
}
```

```out
2 lignes : ["dépôt 100", "retrait 40"]
3 dans la copie, 2 dans le compte
```

Modifier à travers la vue est refusé à la compilation :

```text
error: c.journal() is a readonly str[]: push would change it
  note: change a copy: 'c.journal().copy()' (mfox doc collections)
```

- **Une vue n'est pas un gel** : le propriétaire peut toujours modifier le tableau, et la vue voit les changements.
- Permis : tout ce qui lit (`.len`, `t[i]`, `for`, `contains`, `find`, `==`, `str`, `t + u` qui donne un nouveau tableau). Refusé : `push`, `pop`, `insert`, `remove`, `clear`, `extend`, `sort`, `reverse`, `t[i] = …`, `d[k] = …`.
- La protection traverse les conteneurs : dans un `readonly int[][]`, chaque ligne est un `readonly int[]`, et la tranche d'une vue reste une vue (une tranche partage ses éléments). Elle entre aussi dans les objets : dans un `readonly Point[]`, `pts[0]` est un `readonly Point`, dont on lit les champs sans pouvoir les changer, et dont on n'appelle que les méthodes `readonly self` (voir [Classes](#classes)).
- `T[]` devient `readonly T[]` tout seul (`def total(t: readonly int[])` promet de ne rien modifier) ; l'inverse est refusé : `.copy()` donne une copie modifiable, profonde à travers les conteneurs. Les objets ne sont pas copiés : la copie d'un `readonly Point[]` est un `(readonly Point)[]`, un tableau neuf dont les objets restent des vues.
- Un `Chien[]` se passe là où un `readonly Animal[]` est attendu.
- Un tableau modifiable de vues s'écrit avec des parenthèses : `(readonly int[])[]`.

## Tableaux de taille fixe : T[n]

Quand la taille fait partie du sens (une matrice, un vecteur, une couleur), `T[n]` tient exactement `n` cases, sans allocation séparée. Comme un tuple, c'est une **valeur** : chaque affectation, chaque argument et chaque `return` le copie.

```mfox run
import io;

type Mat = float[4][4];                    // 4 lignes de float[4]
type Vec = float[4];

def identity() -> Mat {
    m: Mat = [[0.0] * 4] * 4;
    for (i := 0; i < 4; i += 1) m[i][i] = 1.0;
    return m;
}

def times(m: Mat, v: Vec) -> Vec {
    r: Vec = [0.0] * 4;
    for (i := 0; i < 4; i += 1) {
        for (j := 0; j < 4; j += 1) r[i] += m[i][j] * v[j];
    }
    return r;
}

def total(t: readonly float[]) -> float {
    s := 0.0;
    for (x in t) s += x;
    return s;
}

def main() {
    m := identity();
    m[0][3] = 10.0;                        // une translation de 10 selon x
    v: Vec = [1.0, 2.0, 3.0, 1.0];
    io.print(times(m, v));
    w := v;                                // une copie
    w[0] = 0.0;
    io.print(f"{v} {w} {v == w}");
    io.print(f"{total(v)} {v.len}");
}
```

```out
[11.0, 2.0, 3.0, 1.0]
[1.0, 2.0, 3.0, 1.0] [0.0, 2.0, 3.0, 1.0] false
7.0 4
```

- **`T[n]` quand la taille fait partie du sens (une matrice, un vecteur), `T[]` sinon.** `n` est un littéral entier ou une constante `int` (`float[N]`), au moins 1 ; la valeur entière prend au plus 4 Kio (un `float[512]`).
- `float[4][4]` est fait de 4 cases `float[4]`. Un littéral est un `T[n]` là où ce type est attendu, et donne toutes les cases : `[[0.0] * 4] * 4` donne 4 lignes distinctes, puisque chaque ligne est une valeur.
- Une case se change dans la place qui tient le tableau, comme le champ d'un tuple : `m[i][j] = 0.0`, `self.m[1][2] += 1.0`, `t[k][0] = 5`. Un paramètre, la variable d'une boucle, une variable capturée et le résultat d'un appel sont refusés.
- Permis : `a.len`, `for`, `==`, `str`, une tranche `a[1..3]` (un nouveau `T[]`), `contains`, `find`, `sort`, `reverse`, et `a.to_array()`, un `T[]` des mêmes cases. Refusés : `push`, `pop`, `insert`, `remove`, `clear`, `extend` : la longueur est fixe.
- Un `T[n]` se passe là où un `readonly T[]` est attendu : la fonction lit les valeurs du moment de l'appel. Rien n'est copié, sauf si la fonction peut garder le tableau. Une variable de type `T[]` ou `readonly T[]` ne prend pas un `T[n]` : écrivez `a.to_array()`.

@page strings | Guide | 6. Chaînes et formatage

# Chaînes et formatage

## Les chaînes

```mfox run
import io;

def main() {
    s := "  Bonjour, le monde  ";
    propre := s.trim();
    io.print(propre.upper());
    io.print(propre.contains("monde"));
    io.print(propre.replace("monde", "mfox"));
    mots := propre.split(", ");
    io.print(mots);
    io.print("-".join(mots));
    io.print("été".len);            // en octets !
    io.print(propre[0..7]);              // tranche, en octets
}
```

```out
BONJOUR, LE MONDE
true
Bonjour, le mfox
["Bonjour", "le monde"]
Bonjour-le monde
5
Bonjour
```

Une `str` est **immuable** : chaque opération donne une nouvelle chaîne.

## Les chaînes multilignes : """…"""

```mfox run
import io;

def main() {
    aide := """
        usage : mfox run fichier.mfox
          --strict   refuse aussi les avertissements
        """;
    io.print(aide);
    nom := "Ayla";
    io.print(f"""
        Bonjour {nom},
        cette ligne est \
        jointe à la suivante.
        """);
}
```

```out
usage : mfox run fichier.mfox
  --strict   refuse aussi les avertissements
Bonjour Ayla,
cette ligne est jointe à la suivante.
```

- Les `"""` d'ouverture finissent leur ligne ; ceux de fermeture sont **seuls sur leur ligne**, et leur indentation est retirée de chaque ligne du texte. On indente donc le texte avec le code.
- Le saut de ligne juste avant les `"""` de fermeture ne fait **pas** partie du texte (`io.print` en ajoute déjà un). Pour finir par `\n`, laisser une ligne vide avant eux.
- Les échappements marchent ; un `\` en fin de ligne joint la ligne suivante. `f"""…"""` insère des valeurs, mais une expression `{…}` reste sur sa ligne.
- Refusés : une ligne moins indentée que les `"""` de fermeture, le mélange d'espaces et de tabulations dans l'indentation retirée, `"""abc"""` sur une ligne (écrire `"abc"`), et `"""` vide (écrire `""`).

- ⚠️ `s.len` compte des **octets** UTF-8, et `s[i]` donne un `byte` : `"été".len` vaut 5. C'est immédiat (comme en Go et en Rust), mais différent de Python. Pour les caractères : `s.chars()` (voir plus bas).
- `lower()` et `upper()` connaissent tout Unicode : `"Élodie".upper()` donne `"ÉLODIE"`.
- La liste complète est dans [str et StrBuilder](#std-str).

## Les caractères : s.chars()

`s.len` et `s[i]` travaillent en octets. Pour les **caractères**, on passe par `s.chars()` :

```mfox run
import io;

def main() {
    s := "Zoé 🦊";
    io.print(f"{s.len} octets, {s.chars().len} caractères");
    for (k, c in s.chars()) io.print(f"{k} : {c}");
    lettres := s.chars();                  // un vrai char[]
    lettres.reverse();
    b := StrBuilder();
    for (c in lettres) b.add(str(c));
    io.print(b);
}
```

```out
9 octets, 5 caractères
0 : Z
1 : o
2 : é
3 :  
4 : 🦊
🦊 éoZ
```

- `for (c in s.chars())` décode au fil de la boucle, sans construire de tableau ; `s.chars().len` compte sans le construire non plus. Hors de ces deux formes, `s.chars()` donne un `char[]` qu'on peut indexer, trancher ou retourner.
- Dans `for (k, c in s.chars())`, `k` est la position **parmi les caractères**, pas en octets. Pour découper une `str`, gardez les positions en octets que donne `s.find(…)`.
- Une `str` est **toujours** de l'UTF-8 valide : une tranche coupée au milieu d'un caractère **panique** (`"été"[0..1]` donne `slice [0..1]: byte 1 is inside a character`). Coupez aux positions que donne `s.find(…)`, qui tombent toujours entre deux caractères.
- ⚠️ Un caractère est un point de code Unicode : un `é` écrit comme `e` suivi d'un accent combinant compte pour 2.

## f"…" : insérer des valeurs dans un texte

```mfox run
import io;

def main() {
    nom := "Ayla";
    vie := 7;
    prix := 3.14159;
    io.print(f"{nom} a {vie} PV");
    io.print(f"{vie} vie{if (vie == 1) "" else "s"}, prix {prix:.2} $");
    io.print(f"[{nom:<8}] [{nom:>8}] [{nom:^8}]");
    io.print(f"[{vie:4}] [{vie:04}] [{vie:+}] [{255:x}] [{5:b}]");
    io.print(f"{{accolades}} {[1, 2, 3]}");
}
```

```out
Ayla a 7 PV
7 vies, prix 3.14 $
[Ayla    ] [    Ayla] [  Ayla  ]
[   7] [0007] [+7] [ff] [101]
{accolades} [1, 2, 3]
```

- Entre les accolades : **n'importe quelle expression**. Après `:`, un **format** vérifié à la compilation :
  - `.2` : deux décimales ; `e` : notation scientifique (`.3e`) ;
  - un nombre : la largeur ; `<`, `>`, `^` : aligner à gauche, à droite, au centre ;
  - `0` : des zéros devant ; `+` : toujours le signe ;
  - `x`, `X`, `b` : hexadécimal, binaire.
- `{{` et `}}` écrivent une accolade.
- L'arrondi suit le nombre tel que mfox l'affiche, comme à la main : `f"{2.675:.2}"` donne `2.68`.
- Une valeur qui peut être `null` est refusée : on écrit `{x ?? "aucun"}`.

## Le texte d'une valeur : str(x)

`str(x)` marche pour les types de base, les tableaux, les dictionnaires, les tuples, les énumérations et les classes qui implémentent `Printable` (voir [Interfaces](#interfaces)). Dans un conteneur, les chaînes gardent leurs guillemets : `str(["a", ""])` donne `["a", ""]`.

## Construire un long texte : StrBuilder

`s = s + x` dans une boucle recopie toute la chaîne à chaque tour (le compilateur avertit). `StrBuilder` ajoute au bout sans recopier :

```mfox run
import io;

def main() {
    b := StrBuilder();
    for (k in 1..=5) {
        b.add(k);
        if (k < 5) b.add(", ");
    }
    b.add_line("");
    b.add(f"total : {15:>4}");
    io.print(b);
}
```

```out
1, 2, 3, 4, 5
total :   15
```

@page classes | Guide | 7. Classes et héritage

# Classes et héritage

## Une classe

```mfox run
import io;

class Compte {
    titulaire: str;
    _solde: int = 0;                  // protected : la classe et ses sous-classes

    def __init__(self, titulaire: str) {
        self.titulaire = titulaire;
    }

    def deposer(self, montant: int) {
        self._solde += montant;
    }

    def solde(self) -> int {
        return self._solde;
    }

    def vide() -> Compte {            // sans self : méthode statique
        return Compte("personne");
    }
}

def main() {
    c := Compte("Ayla");              // pas de new
    c.deposer(50);
    c.deposer(25);
    io.print(f"{c.titulaire} : {c.solde()} $");
    io.print(Compte.vide().titulaire);
}
```

```out
Ayla : 75 $
personne
```

- Les champs sont tous déclarés en haut, avec leur type. Chacun a une valeur par défaut, ou reçoit une valeur dans `__init__` sur tous les chemins.
- `Compte("Ayla")` crée l'objet et appelle `__init__`. Il n'y a pas de `new`.
- Une méthode d'instance a `self` en premier paramètre, sans type. Une méthode sans `self` est **statique** : `Compte.vide()`.
- La **visibilité** vient du nom : `solde` est public, `_solde` protected (la classe et ses sous-classes), `__solde` private (la classe seule).

## Héritage

```mfox run
import io;

class Joueur {
    nom: str;
    _vie: int = 100;

    def __init__(self, nom: str) { self.nom = nom; }

    def subir(self, degats: int) {
        self._vie -= degats;
    }

    def etat(self) -> str { return f"{self.nom} : {self._vie} PV"; }
}

class Mage(Joueur) {
    mana: int = 50;

    def subir(self, degats: int) {      // redéfinit Joueur.subir
        super.subir(degats / 2);        // un bouclier : moitié des dégâts
    }
}

def main() {
    equipe: Joueur[] = [Joueur("Bran"), Mage("Ayla")];
    for (j in equipe) {
        j.subir(40);
        io.print(j.etat());
        if (j is Mage) io.print(f"  mana : {j.mana}");
    }
}
```

```out
Bran : 60 PV
Ayla : 80 PV
  mana : 50
```

- Une classe a **au plus une** classe parente, écrite entre parenthèses. Elle hérite des champs et des méthodes.
- Toutes les méthodes sont **virtuelles** : la version de la vraie classe de l'objet est appelée. La méthode qui redéfinit doit avoir exactement la même signature.
- `super.methode(…)` appelle la version de la parente ; `super.__init__(…)` son constructeur.
- `j is Mage` teste la classe réelle. Dans le bloc, le compilateur sait que `j` est un `Mage` : `j.mana` est permis (*smart cast*).
- Une classe `sealed` (scellée) ne peut pas être créée elle-même, et ses sous-classes sont toutes dans le même fichier : un `match` peut alors vérifier qu'aucun cas n'est oublié (voir [match](#enums)).

## Tester un type avec is

`x is Classe` est vrai si `x` est un objet de cette classe ou d'une de ses sous-classes. Après un `is` vrai, le compilateur **rétrécit** le type de la variable : on peut utiliser ce qu'a la sous-classe sans conversion.

```mfox run
import io;

class Joueur {
    nom: str;
    def __init__(self, nom: str) { self.nom = nom; }
}

class Mage(Joueur) {
    mana: int;
    def __init__(self, nom: str, mana: int) {
        super.__init__(nom);
        self.mana = mana;
    }
}

def puissance(j: Joueur) -> int {
    if (!(j is Mage)) return 0;        // sortie anticipée
    return j.mana;                     // ici j est un Mage
}

def decrire(j: Joueur?) -> str {
    if (j is Mage && j.mana > 50) return f"{j.nom}, mage puissant";
    if (j == null) return "personne";
    return j.nom;                      // ici j est un Joueur
}

def main() {
    equipe: Joueur?[] = [Joueur("Ana"), Mage("Zed", 80), null];
    for (j in equipe) {
        io.print(f"{decrire(j)} : {if (j != null) puissance(j) else -1}");
    }
}
```

```out
Ana : 0
Zed, mage puissant : 80
personne : -1
```

- Le rétrécissement vaut dans le bloc du `if`, à droite de `&&`, et **après une sortie anticipée** (`return`, `break`, `continue`) quand la condition était fausse : c'est le cas de `puissance`.
- Il ne vaut que pour les **variables locales et les paramètres**, pas pour les champs (un autre code pourrait les changer) : copiez le champ dans une variable d'abord.
- **Affecter** une variable lui redonne le type de la valeur affectée : après `cur = cur.suivant;`, `cur` redevient un `Noeud?`.
- Un `while` est rétréci par sa condition : dans `while (cur != null) { … }`, `cur` n'est pas `null`.
- Un `is` toujours faux (deux classes sans lien) est une erreur.
- Avec une **interface** que le type n'a pas, `x is Printable` donne un `Joueur & Printable` : la variable garde tout ce qu'a `Joueur` et gagne les méthodes de l'interface (voir [Interfaces](#interfaces)). Ce type n'existe qu'après un `is` : on ne peut pas l'écrire soi-même.
- Les mêmes règles valent pour `null` (`if (x != null)`, [Null](#null)) et pour les erreurs (`r is Error`, [Erreurs](#errors)).

## Méthodes qui ne changent rien : readonly self

Une méthode marquée `readonly self` promet de ne rien changer à l'objet, et le compilateur le vérifie. Ce sont les seules méthodes qu'on peut appeler sur une **vue** d'un objet (`readonly Compteur`, voir [Vues en lecture seule](#collections)), par exemple un paramètre qui promet de ne rien modifier, ou une capture dans un fil.

```mfox run
import io;

class Compteur(Printable) {
    n: int = 0;
    def ajouter(self) { self.n += 1; }
    def valeur(readonly self) -> int { return self.n; }   // vérifié : ne change rien
    def __str__(readonly self) -> str { return f"Compteur({self.n})"; }
}

def total(t: readonly Compteur[]) -> int {
    s := 0;
    for (c in t) s += c.valeur();            // c est un readonly Compteur
    return s;
}

def main() {
    t := [Compteur(), Compteur()];
    t[0].ajouter();
    t[0].ajouter();
    t[1].ajouter();
    io.print(f"total {total(t)}, premier {t[0]}");
}
```

```out
total 3, premier Compteur(2)
```

Sur une vue, une méthode non marquée est refusée, avec ce qu'elle change ou la façon de la marquer :

```text
error: c is a readonly Compteur: ajouter is not a readonly method (mfox doc ref-classes)
  note: ajouter assigns self.n, line 5
```

- Les méthodes spéciales `__str__`, `__eq__`, `__hash__` et `__cmp__` sont toujours `readonly` ; pour `__eq__` et `__cmp__`, l'autre objet est aussi une vue : `def __eq__(readonly self, autre: readonly Point)`.
- Le marqueur s'écrit dans **chaque** redéfinition et dans chaque classe qui implémente l'interface ; l'oublier est une erreur qui donne la ligne à écrire. Une redéfinition peut ajouter `readonly`, jamais l'enlever.
- Un accesseur `readonly` qui rend une partie de l'objet la rend **avec les droits de l'appelant**, comme une case de tableau : modifiable sur un objet modifiable, une vue sur une vue. Une partie déclarée `readonly`, ou un paramètre en vue, se rend avec `-> readonly T`.
- `__iter__` n'est pas marqué : un `for` sur la vue d'une classe `Iterable` est refusé ; exposez ses cases par une méthode `def items(readonly self) -> T[]`.
- Les poignées (`Channel`, `Shared`, `Thread`, `io.Reader`, `io.Writer`, `net.Conn`, `net.Listener`, `net.ConnReader`, `net.ConnWriter`) ne sont jamais des vues : ce qu'elles donnent est partagé.

## Les méthodes spéciales

| Méthode | Sert à | Interface à déclarer |
|---|---|---|
| `__init__(self, …)` | construire l'objet | aucune |
| `__str__(readonly self) -> str` | `str(x)`, `f"{x}"` | `Printable` |
| `__eq__(readonly self, autre: readonly Self) -> bool` | `==` et `!=` | `Equatable` |
| `__hash__(readonly self) -> int` | servir de clé de dictionnaire | `Hashable` |
| `__cmp__(readonly self, autre: readonly Self) -> int` | `<`, `<=`, `>`, `>=`, `t.sort()` sans fonction (négatif, 0 ou positif) | `Comparable` |
| `__iter__(self) -> Iterator[T]` | `for (x in objet)` | `Iterable[T]` |
| `__next__(self) -> T?` | la valeur suivante, `null` à la fin | `Iterator[T]` |

On ne peut pas inventer d'autres noms `__x__`. Sans `__eq__`, `==` sur deux objets compare leur **identité** (le même objet).

@page interfaces | Guide | 8. Interfaces et génériques

# Interfaces et génériques

## Interfaces

Une interface liste des méthodes qu'une classe promet de fournir :

```mfox run
import io;

interface Forme {
    def aire(self) -> float;
    def decrire(self) -> str { return f"aire {self.aire():.1}"; }   // par défaut
}

class Carre(Forme) {
    cote: float;
    def __init__(self, cote: float) { self.cote = cote; }
    def aire(self) -> float { return self.cote * self.cote; }
}

class Cercle(Forme) {
    r: float;
    def __init__(self, r: float) { self.r = r; }
    def aire(self) -> float { return 3.14159 * self.r * self.r; }
    def decrire(self) -> str { return "un cercle, " + f"aire {self.aire():.1}"; }
}

def main() {
    formes: Forme[] = [Carre(2.0), Cercle(1.0)];
    for (f in formes) io.print(f.decrire());
}
```

```out
aire 4.0
un cercle, aire 3.1
```

- Une classe **nomme** les interfaces qu'elle implémente : `class Mage(Joueur, Forme)`, la classe parente d'abord. Le compilateur vérifie qu'aucune méthode ne manque.
- Une méthode peut avoir un corps **par défaut**, que la classe peut redéfinir.
- Une interface s'utilise comme type : variable, paramètre, tableau (`Forme[]`).

## Tester une interface avec is

Après `s is Nomme`, `s` garde **tout** ce qu'il avait et gagne l'interface : son type devient `Forme & Nomme`.

```mfox run
import io;

interface Nomme {
    def nom(self) -> str;
}

class Forme {
    def aire(self) -> float { return 0.0; }
}

class Cercle(Forme, Nomme) {
    r: float = 1.0;
    def aire(self) -> float { return 3.14 * self.r * self.r; }
    def nom(self) -> str { return "cercle"; }
}

class Carre(Forme) {}

def etiquette[U: Nomme](u: U) -> str {
    return f"<{u.nom()}>";
}

def decrire(f: Forme) {
    if (f is Nomme) {
        io.print(f"{f.nom()}, aire {f.aire():.2} {etiquette(f)}");   // Forme & Nomme
    } else {
        io.print(f"forme sans nom, aire {f.aire():.2}");               // Forme
    }
}

def main() {
    formes: Forme[] = [Cercle(), Carre()];
    for (f in formes) decrire(f);
}
```

```out
cercle, aire 3.14 <cercle>
forme sans nom, aire 0.00
```

- On utilise les membres des deux types, et on passe la valeur là où l'un ou l'autre est attendu, y compris à une fonction générique `[U: Nomme]`.
- Le type `Forme & Nomme` apparaît dans les messages, mais **ne s'écrit pas** dans le code : il n'existe qu'après un `is`.
- Si les deux types ont un membre de même nom avec des signatures différentes, son **utilisation** est refusée ; on choisit avec une variable typée : `v: Forme = f;`.
- Si le type testé est une sous-classe (`f is Cercle`), c'est un simple rétrécissement ; une interface déjà gagnée reste (`Cercle & Nomme`).
- Dans le `else`, et après une affectation, la variable reprend son type d'origine.
- `is` sur un paramètre générique `T` n'est permis que si `T` est contraint par une interface (`[T: Forme]`) : sinon `T` pourrait être un `int`.

## Les interfaces standard

```mfox run
import io;

class Point(Printable, Hashable) {
    x: int;
    y: int;
    def __init__(self, x: int, y: int) { self.x = x; self.y = y; }
    def __str__(readonly self) -> str { return f"({self.x}, {self.y})"; }
    def __eq__(readonly self, autre: readonly Point) -> bool { return self.x == autre.x && self.y == autre.y; }
    def __hash__(readonly self) -> int { return self.x * 31 + self.y; }
}

def main() {
    p := Point(1, 2);
    io.print(f"p = {p}");
    io.print(p == Point(1, 2));
    noms := {p: "départ"};
    io.print(noms[Point(1, 2)]);
}
```

```out
p = (1, 2)
true
départ
```

| Interface | Méthode | Donne |
|---|---|---|
| `Printable` | `__str__(readonly self) -> str` | `str(x)`, `f"{x}"`, `b.add(x)` |
| `Equatable` | `__eq__(readonly self, autre: readonly Self) -> bool` | `==`, `!=`, `t.contains(x)` |
| `Hashable` (inclut `Equatable`) | `__hash__(readonly self) -> int` | clé de dictionnaire |
| `Comparable` | `__cmp__(readonly self, autre: readonly Self) -> int` (d'office pour `int`, `str`, `char`, `byte`, `i32`, `u32`) | `<`, `>`, `math.max`, `t.sort()` sans fonction |
| `Iterable[T]` | `__iter__(self) -> Iterator[T]` | `for (x in objet)` |
| `Iterator[T]` (inclut `Iterable[T]`) | `__next__(self) -> T?` | une valeur après l'autre ; se parcourt aussi directement |

`int`, `str`, `char`, `bool`, `byte`, `i32`, `u32` et les énumérations sont `Printable` et `Hashable` d'office. `float` et `f32` sont seulement `Printable` : `NaN` n'est égal à rien, il casserait un dictionnaire.

## Génériques

Une fonction ou une classe peut prendre des **types en paramètre**, écrits entre crochets :

```mfox run
import io;

class Pile[T] {
    cases: T[] = [];
    def empiler(self, x: T) { self.cases.push(x); }
    def depiler(self) -> T? {
        if (self.cases.len == 0) return null;
        return self.cases.pop();
    }
}

def afficher_tous[T: Printable](t: T[]) {
    for (x in t) io.write(f"<{x}> ");
    io.print("");
}

def main() {
    p := Pile[str]();
    p.empiler("a");
    p.empiler("b");
    io.print(p.depiler() ?? "vide");
    afficher_tous([1, 2, 3]);
    afficher_tous(["x", "y"]);
}
```

```out
b
<1> <2> <3> 
<x> <y> 
```

- `[T: Printable]` est une **contrainte** : `T` doit implémenter `Printable`. Plusieurs contraintes : `[T: Printable + Equatable]`.
- Le compilateur produit une copie par type utilisé (*monomorphisation*) : aucun coût à l'exécution.
- Le type se déduit souvent des arguments ; sinon on l'écrit : `Pile[str]()`.

## Interfaces génériques : Iterable et Iterator

Une interface peut aussi prendre des types en paramètre : `interface Mapper[A, B] { def apply(self, a: A) -> B; }`, puis `class Longueur(Mapper[str, int])`. Les deux plus utiles sont dans le prélude : **`Iterable[T]`** (« on peut le parcourir avec `for` ») et **`Iterator[T]`** (« donne une valeur après l'autre »).

```mfox run
import io;

class Pile[T](Iterable[T]) {
    cases: T[] = [];
    def empiler(self, x: T) { self.cases.push(x); }
    def __iter__(self) -> Iterator[T] { return self.cases.__iter__(); }   // délègue au tableau
}

class Compte(Iterator[int]) {          // 0, 1, …, fin - 1
    k: int = 0;
    fin: int;
    def __init__(self, fin: int) { self.fin = fin; }
    def __next__(self) -> int? {
        if (self.k == self.fin) return null;   // null : c'est fini
        self.k += 1;
        return self.k - 1;
    }
}

def somme(c: Iterable[int]) -> int {
    s := 0;
    for (x in c) s += x;
    return s;
}

def main() {
    p := Pile[int]();
    p.empiler(4);
    p.empiler(5);
    io.print(f"{somme([1, 2, 3])} {somme(p)} {somme(Compte(4))}");

    c := Compte(3);
    io.print(f"{somme(c)} puis {somme(c)}");   // un itérateur ne se parcourt qu'une fois
    io.print(f"{somme(p)} puis {somme(p)}");   // une Pile, autant de fois qu'on veut
}
```

```out
6 9 6
3 puis 0
9 puis 9
```

- `for (x in objet)` appelle `__iter__()` une fois, puis `__next__()` jusqu'à `null`. Un `Iterable[int?]` est donc refusé : un `null` arrêterait la boucle.
- Les **tableaux**, les **dictionnaires** (leurs clés) et `thread.Channel` sont `Iterable` d'office : `somme([1, 2, 3])` marche, et `self.cases.__iter__()` délègue à un tableau. Une boucle directe sur un tableau ne paie pas ce détour.
- ⚠️ **Un itérateur ne se parcourt qu'une fois** : la seconde boucle sur `c` est vide, elle reprend où la première s'est arrêtée. Une classe dont `__iter__` crée un nouvel itérateur, comme `Pile`, se parcourt autant de fois qu'on veut.
- `for (k, x in objet)` est refusé sur un `Iterable` : il n'a pas de position. Comptez vous-même, ou passez un tableau.
- Une classe n'implémente qu'une instance d'une interface : `class X(Iterable[int], Iterable[str])` est refusé. Et un `Iterable[Mage]` n'est pas un `Iterable[Joueur]`.
- `x is Iterable[int]` s'écrit avec ses types ; `x is Iterable` seul est refusé.
- Avec une vue, la protection suit : un `readonly int[][]` donne un `Iterable[readonly int[]]`.

@page null | Guide | 9. L'absence de valeur : null

# L'absence de valeur : null

En mfox, une variable ordinaire ne peut **jamais** valoir `null`. Pour dire « une valeur, ou rien », on ajoute `?` au type :

```mfox run
import io;

class Joueur {
    nom: str;
    arme: str? = null;
    def __init__(self, nom: str) { self.nom = nom; }
}

def trouver(equipe: Joueur[], nom: str) -> Joueur? {
    for (j in equipe) {
        if (j.nom == nom) return j;
    }
    return null;
}

def main() {
    equipe := [Joueur("Ayla"), Joueur("Bran")];
    equipe[0].arme = "arc";

    j := trouver(equipe, "Ayla");
    if (j != null) {
        io.print(j.nom);                     // ici j est un Joueur
    }
    io.print(trouver(equipe, "Zed")?.nom ?? "personne");
    io.print(j?.arme ?? "aucune");

    if (b := trouver(equipe, "Bran")) {
        io.print(f"{b.nom} : {b.arme ?? "mains nues"}");
    }
}
```

```out
Ayla
personne
arc
Bran : mains nues
```

- `T?` veut dire « un `T` ou `null` ». Utiliser un `T?` comme un `T` est refusé tant qu'on n'a pas vérifié.
- Après `if (j != null)`, le compilateur sait que `j` n'est pas `null` dans le bloc (*smart cast*). Ça marche aussi après un retour anticipé : `if (j == null) return;`.
- `x?.champ` donne `null` si `x` est `null`, sinon le champ. Ça s'enchaîne : `j?.arme?.len`.
- `x ?? defaut` donne `x`, ou `defaut` si `x` est `null`.
- `if (x := expr)` entre dans le bloc seulement si la valeur n'est pas `null`, et `x` y est une vraie valeur. C'est la façon de vérifier un **champ** (`if (a := self.arme)`), car le compilateur ne suit pas les champs, qui pourraient changer entre la vérification et l'utilisation.

@page errors | Guide | 10. Erreurs et paniques

# Erreurs et paniques

mfox distingue deux choses :

- **une erreur prévue** (fichier absent, texte qui n'est pas un nombre) : la fonction la **retourne**, et son type le dit : `T!` ;
- **un bug** (indice hors limites, division par zéro) : le programme **panique**, c'est-à-dire s'arrête net en montrant la ligne.

## T! : un résultat qui peut échouer

```mfox run
import io;

class SaisieInvalide(Error) {
    valeur: int;
    def __init__(self, message: str, valeur: int) {
        super.__init__(message);
        self.valeur = valeur;
    }
}

def lire_age(texte: str) -> int! {
    age := try texte.trim().to_int();       // une erreur remonte telle quelle
    if (age < 0) return SaisieInvalide("âge négatif", age);
    return age;
}

def main() {
    io.print(lire_age("42") catch -1);
    io.print(lire_age("abc") catch -1);

    r := lire_age("-5");
    if (r is SaisieInvalide) {
        io.print(f"{r.message} ({r.valeur})");
    } else if (r is ParseError) {
        io.print(f"pas un nombre : {r.text}");
    } else {
        io.print(f"âge : {r}");
    }
}
```

```out
42
-1
âge négatif (-5)
```

- Une erreur est un objet d'une classe qui hérite de `Error` (champ `message`). La fonction la **retourne** : `return SaisieInvalide(…)`.
- **`try f()`** : si `f()` échoue, l'erreur remonte à l'appelant (permis seulement dans une fonction qui retourne elle-même un `!`).
- **`f() catch valeur`** : une valeur de repli si `f()` échoue.
- **`r is UneErreur`** : examiner l'erreur. Dans chaque branche, `r` a le bon type.
- Utiliser un `int!` comme un `int` sans l'avoir traité est refusé à la compilation.

## La liste des erreurs, déduite par le compilateur

On écrit seulement `T!`, mais le compilateur **calcule** quelles erreurs une fonction peut retourner. Ci-dessus, `lire_age` peut échouer avec `ParseError` (de `to_int`) ou `SaisieInvalide`. Si les branches `is` couvrent toute la liste, pas besoin d'une branche « toute autre erreur » ; s'il en manque une, le compilateur la nomme :

```text
error: r can still be a ParseError: add 'r is ParseError' or 'r is Error'
```

Et si une fonction se met un jour à produire une nouvelle erreur, chaque appelant qui croyait tout couvrir est signalé. `mfox check --errors fichier.mfox` affiche la liste de chaque fonction ; l'extension VS Code la montre au survol.

## Les erreurs de la bibliothèque standard

| Classe | Qui la retourne | Champs |
|---|---|---|
| `io.FileError` | les fonctions de fichiers d'`io` et d'`os` | `path`, `kind` (`io.FileProblem.NotFound`, `PermissionDenied`, `AlreadyExists`, `NotADirectory`, `IsADirectory`, `NotEmpty`, `InvalidUtf8`, `Other`), `line` |
| `ParseError` | `to_int`, `to_float`, `str.from_bytes` | `text` |
| `os.RunError` | `os.run`, `os.run_as` | `program` |

## Ignorer une erreur

```mfox run
import io;

def sauvegarder(nom: str) -> Null! {
    if (nom.len == 0) return Error("pas de nom");
    io.print(f"{nom} sauvegardée");
}

def main() {
    sauvegarder("partie");     // avertissement ; panique si l'appel échoue
    sauvegarder("") catch null;   // ignorée volontairement : ni avertissement, ni panique
}
```

```out
partie sauvegardée
warning: the result (Null!) is not used: if it is an error, the program will panic (mfox doc errors)
 --> main.mfox:9:5
  |
9 |     sauvegarder("partie");     // avertissement ; panique si l'appel échoue
  |     ^^^^^^^^^^^^^^^^^^^^^ handle it (try, catch, 'is Error') or ignore it deliberately: '… catch null;'
```

Un résultat d'erreur ignoré ne passe jamais en silence : le compilateur avertit (refuse avec `--strict`), et si l'erreur arrive vraiment, le programme panique.

## Affirmer qu'un appel ne peut pas échouer : catch panic

Quand on **sait** qu'une erreur est impossible, `catch panic` le dit : la valeur est un `T`, et si l'erreur arrive quand même, c'est un bug, donc une panique qui nomme l'erreur.

```mfox run
import io;

def main() {
    n := "42".to_int() catch panic;       // une constante : ne peut pas échouer
    io.print(n + 1);
    m := "4x".to_int() catch panic;       // hypothèse fausse : panique
    io.print(m);
}
// code: 101
```

```out
43
main.mfox:6:10: panic: unexpected error, caught by 'catch panic' (ParseError): "4x" is not an int
```

- `catch null` : « j'ignore cette erreur exprès ». `catch panic` : « cette erreur est impossible ». Ce ne sont pas deux façons de faire la même chose.
- Pour une valeur de repli, `catch valeur` ; pour transmettre l'erreur, `try`.

## main peut retourner une erreur

```mfox run
// code: 1
import io;

def main() -> Null! {
    texte := try io.read_file("config.txt");
    io.print(texte);
}
```

```out
unhandled error (FileError): config.txt: file not found
```

Une erreur non traitée dans `main` est affichée, et le programme se termine avec le code 1.

## Les paniques

```mfox run
import io;

def main() {
    t := [1, 2, 3];
    io.print("avant");
    io.print(t[5]);
    io.print("jamais affiché");
}
// code: 101
```

```out
avant
main.mfox:6:14: panic: index 5 out of bounds (length 3)
```

Une panique ne s'attrape pas : c'est un bug à corriger. Le code de sortie est **101**. Une récursion trop profonde donne `panic: stack overflow` (sans position). `panic("message")` en provoque une volontairement. Quand une fonction de la bibliothèque standard panique (par exemple `random.choice` sur un tableau vide), le message montre **votre** ligne, pas celle de la bibliothèque.

@page enums | Guide | 11. Énumérations et match

# Énumérations et match

## Énumérations

```mfox run
import io;

enum Couleur {
    Pique,
    Coeur,
    Carreau,
    Trefle,
}

enum Code {
    Ok = 0,
    Erreur = 1,
    Panique = 101,
}

def main() {
    c := Couleur.Coeur;
    io.print(c);                         // le nom
    io.print(int(Code.Panique));         // le nombre
    io.print(Code.from_int(1) ?? Code.Ok);
    io.print(c == Couleur.Pique);
}
```

```out
Coeur
101
Erreur
false
```

- Une valeur s'écrit toujours avec le nom du type : `Couleur.Coeur`. Une énumération n'est pas un `int` : `c == 3` est refusé.
- `int(e)` donne le numéro, `str(e)` le nom, `Type.from_int(n)` fait l'inverse (un `Type?`).
- `Type.values()` donne toutes les valeurs, dans l'ordre de déclaration (un nouveau `Type[]`) : `for (s in Suit.values())`. Une énumération est un type, pas une valeur : `for (s in Suit)` est refusé.

## match

```mfox run
import io;

enum Couleur { Pique, Coeur, Carreau, Trefle }

def rouge(c: Couleur) -> bool {
    match (c) {
        Couleur.Coeur, Couleur.Carreau => return true;
        Couleur.Pique, Couleur.Trefle => return false;
    }
}

sealed class Forme {}
class Rond(Forme) { r: int = 1; }
class Rect(Forme) { l: int = 2; h: int = 3; }

def aire(f: Forme) -> int {
    match (f) {
        is Rond => return 3 * f.r * f.r;
        is Rect => return f.l * f.h;
    }
}

def main() {
    io.print(rouge(Couleur.Carreau));
    io.print(aire(Rect()));
    n := 7;
    match (n) {
        0 => io.print("zéro");
        1, 2, 3 => io.print("petit");
        else => io.print("grand");
    }
}
```

```out
true
6
grand
```

- Les motifs sont des **valeurs constantes** (nombres, chaînes, caractères, valeurs d'énumération, `true`, `false`, `null`) ou des tests de classe `is K`. Plusieurs motifs se séparent par des virgules.
- On ne passe **jamais** d'une branche à la suivante : pas de `break` à écrire.
- Sans `else`, le compilateur exige **tous les cas** : toutes les valeurs d'une énumération, `true` et `false`, `null` pour un `T?`, toutes les sous-classes d'une classe `sealed`. Le message nomme les cas oubliés.
- Exception : une énumération **ouverte** de la bibliothèque, comme `io.FileProblem`, peut gagner des valeurs dans une version suivante. Un `match` sur elle exige donc toujours un `else`, même s'il liste toutes ses valeurs d'aujourd'hui.
- Dans une branche `is Rect`, le sujet est un `Rect`.

@page modules | Guide | 12. Modules et projets

# Modules et projets

## Un fichier = un module

Un projet avec deux fichiers :

```mfox run
// fichier: geo/point.mfox
class Point {
    x: int;
    y: int;
    def __init__(self, x: int, y: int) { self.x = x; self.y = y; }
}

def distance2(a: Point, b: Point) -> int {
    dx := a.x - b.x;
    dy := a.y - b.y;
    return dx * dx + dy * dy;
}

static def aide() {}          // static : privé à ce fichier
```

```mfox run
import io;
import geo.point;
from geo.point import Point;

def main() {
    a := Point(0, 0);
    b := point.Point(3, 4);
    io.print(point.distance2(a, b));
}
```

```out
25
```

- `import geo.point;` charge `geo/point.mfox` (à partir du dossier du fichier principal, ou de `--root`), et ses noms s'écrivent `point.Nom` (le dernier morceau du chemin).
- `import geo.point as p;` choisit le préfixe ; `from geo.point import Point, distance2;` importe des noms sans préfixe.
- Tout ce qui n'est pas `static` est public. `static` devant une déclaration de premier niveau la garde privée au fichier.
- Les imports circulaires sont permis. Il n'y a pas d'`import *`.
- Les modules de la bibliothèque standard (`io`, `os`, `math`, `time`, `random`, `json`, `thread`, `net`, `testing`, `term`) s'importent de la même façon.
- Un nom déclaré par le programme **masque** un nom du prélude dans son module : une `class Error` à vous est celle de votre module (`--strict` le signale). Ainsi, un nom ajouté au prélude dans une version suivante ne casse jamais un programme.
- De même, un module du projet **masque** le module standard du même nom : avec un `json.mfox` dans le projet, `import json;` le prend (`--strict` le signale). Renommez le fichier pour garder le module standard.

## Les variables globales

```mfox run
import io;

static parties: int = 0;                 // une globale privée au fichier
const VERSION: str = "1.2";              // une constante

def main() {
    parties += 1;
    io.print(f"version {VERSION}, {parties} partie");
}
```

```out
version 1.2, 1 partie
```

- Une `const` est un type de base, une `str` ou une énumération. Pour un tableau ou un objet, on utilise une globale ; une table qui ne change jamais est `readonly`, et peut alors s'écrire en MAJUSCULES, comme `PREMIERS` ci-dessous.
- Une globale peut avoir **n'importe quelle valeur**, y compris un objet construit par une fonction. Toutes sont calculées **avant `main`**, dans un ordre fixé à la compilation : chaque module après ceux qu'il importe, et chaque globale après celles qu'elle lit (même à travers les fonctions qu'elle appelle).

```mfox run
import io;

class Registre {
    noms: str[] = [];
}

static registre: Registre = remplir();          // peut être écrite avant ce qu'elle utilise
static PREMIERS: readonly int[] = [2, 3, 5, 7];

def remplir() -> Registre {
    r := Registre();
    for (p in PREMIERS) r.noms.push(f"n{p}");
    return r;
}

def main() {
    io.print(registre.noms);
}
```

```out
["n2", "n3", "n5", "n7"]
```

- Deux globales qui ont besoin l'une de l'autre sont une **erreur de compilation**, qui montre le chemin : `'a' reads 'b' through make_a; 'b' reads 'a' through make_b`.
- `try` est refusé dans la valeur d'une globale (traiter l'erreur avec `catch`). Une panique pendant le calcul donne la position de la globale.

@page files | Guide | 13. Fichiers

# Fichiers

## Un fichier entier

```mfox run
import io;

def main() -> Null! {
    try io.write_file("notes.txt", "Ayla 85\nBran 40\n");
    try io.append_file("notes.txt", "Cyd 72\n");
    texte := try io.read_file("notes.txt");    // tout le fichier, vérifié
    for (ligne in texte.lines()) {
        morceaux := ligne.split(" ");
        io.print(f"{morceaux[0]:<5} {morceaux[1]:>3}");
    }
    io.print(f"{texte.len} octets");
}
```

```out
Ayla   85
Bran   40
Cyd    72
23 octets
```

## Lire et écrire au fil de l'eau

Pour un gros fichier, ou pour écrire petit à petit :

```mfox run
import io;

def main() -> Null! {
    w := try io.open_write("carres.txt");
    for (k in 1..=4) w.print(f"{k} {k * k}");
    try w.close();

    r := try io.open_read("carres.txt");
    total := 0;
    for (ligne in r) {
        l := try ligne;                          // chaque ligne peut être une erreur
        total += try l.split(" ")[1].to_int();
    }
    io.print(f"somme des carrés : {total}");
}
```

```out
somme des carrés : 30
```

- `io.open_read` donne un `io.Reader`, `io.open_write` et `io.open_append` un `io.Writer`. Écrire dans un fichier ouvert en lecture est une erreur de compilation.
- `for (ligne in r)` lit chaque ligne, sans le saut de ligne. Chaque `ligne` est un `str!` : le compilateur oblige à la traiter (`l := try ligne;`), et une variable de ligne jamais lue est refusée, pour qu'aucune erreur ne se perde.
- Pour un petit fichier, le plus simple reste `try io.read_file(…)` puis `.lines()` : une seule erreur à traiter.
- `w.write(x)` et `w.print(x)` acceptent tout ce que `str(x)` accepte, sans et avec fin de ligne (les mêmes noms qu'`io.write` et `io.print`).
- Un fichier se **ferme tout seul** quand plus rien ne le référence. `close()` sert à fermer plus tôt et à récupérer une erreur d'écriture (disque plein…). Une fermeture automatique qui échoue panique : une erreur ne se perd jamais.

## Texte mal encodé et octets

Une `str` est **toujours** de l'UTF-8 valide. Tout texte lu est donc vérifié : un fichier en latin-1, par exemple, donne une erreur qui cite sa ligne (`data.txt:12: invalid UTF-8 at byte 5`), jamais une panique. Dans une boucle, on peut sauter les lignes fautives et continuer :

```mfox run
import io;

def main() -> Null! {
    try io.write_bytes("melange.txt", [byte(97), byte(10), byte(233), byte(10), byte(98), byte(10)]);   // "a", un é en latin-1, "b"
    r := try io.open_read("melange.txt");
    for (ligne in r) {
        if (ligne is Error) {
            io.print(f"sautée : {ligne.message}");
            continue;
        }
        io.print(f"lue : {ligne}");                // ici, ligne est un str
    }
    octets := try io.read_bytes("melange.txt");     // les octets, sans vérification
    io.print(f"{octets.len} octets");
}
```

```out
lue : a
sautée : melange.txt:2: invalid UTF-8 at byte 0
lue : b
6 octets
```

- Après une ligne mal encodée, la lecture reprend à la ligne suivante. Une **erreur de lecture** (un disque qui lâche) est donnée une fois, puis la boucle s'arrête.
- `io.read_file` rend une `io.FileError` de sorte `InvalidUtf8`, dont le champ `line` donne la ligne.
- Les octets ne sont jamais vérifiés : `io.read_bytes`, `io.write_bytes`, `r.read_bytes(limit)`, `w.write_bytes(data)`. Pour passer des octets au texte : `str.from_bytes(data)`, qui vérifie.
- Sur le terminal, la boucle s'écrit `while (ligne := try io.read_line()) { … }`, dans une fonction qui rend `Null!`.

## Fichiers et dossiers

```mfox run
import io;
import os;

def main() -> Null! {
    try os.make_dir("essai/sous");           // crée aussi les parents
    try io.write_file("essai/a.txt", "x");
    io.print(try os.list_dir("essai")); // trié
    io.print(os.exists("essai/a.txt"));
    try os.rename("essai/a.txt", "essai/b.txt");
    r := os.remove("essai");
    if (r is io.FileError) io.print(f"refusé : {r.kind}");
    try os.remove("essai/b.txt");
    try os.remove("essai/sous");
    try os.remove("essai");
}
```

```out
["a.txt", "sous"]
true
refusé : NotEmpty
```

@page threads | Guide | 14. Fils et canaux

# Fils et canaux

`import thread;` lance des **fils** d'exécution qui travaillent en même temps, sur plusieurs cœurs. La règle de mfox : **rien n'est partagé**. Un fil reçoit une **copie** de ce qu'il capture, et un **canal** porte des copies d'un fil à l'autre. Il n'y a donc jamais deux fils qui modifient le même objet, et les programmes sans fils ne paient rien. Quand une valeur doit vraiment être partagée, un `thread.Shared` la garde derrière un verrou (voir plus bas).

```mfox run
import io;
import thread;
from thread import Channel, Thread;

class Commande(Sendable) {
    article: str;
    quantite: int;
    def __init__(self, article: str, quantite: int) {
        self.article = article;
        self.quantite = quantite;
    }
}

def somme_des_carres(nombres: int[]) -> int {
    fils: Thread[int][] = [];
    milieu := nombres.len / 2;
    for (moitie in [nombres[..milieu], nombres[milieu..]]) {
        fils.push(thread.start(def() -> int {     // moitie est copiée dans le fil
            s := 0;
            for (x in moitie) s += x * x;
            return s;
        }));
    }
    total := 0;
    for (t in fils) total += t.join();
    return total;
}

def preparer(entree: Channel[Commande], sortie: Channel[str]) {
    for (c in entree) sortie.send(f"{c.quantite} × {c.article} prêt");
    sortie.close();
}

def main() {
    io.print(f"somme : {somme_des_carres([1, 2, 3, 4, 5, 6])}");

    commandes := Channel[Commande](8);
    pretes := Channel[str](8);
    cuisine := thread.start(def() => preparer(commandes, pretes));
    commandes.send(Commande("café", 2));
    commandes.send(Commande("croissant", 3));
    commandes.close();                           // sinon la cuisine attendrait toujours
    for (l in pretes) io.print(l);
    cuisine.join();
}
```

```out
somme : 91
2 × café prêt
3 × croissant prêt
```

## Lancer et attendre

| Écriture | Rôle |
|---|---|
| `t := thread.start(def() => …)` | lance la lambda (ou une fonction nommée) dans un nouveau fil ; donne un `Thread[T]` |
| `t.join() -> T` | attend la fin du fil et donne ce qu'il a rendu (une seule fois) |

- Ce que la lambda **capture est copié** au départ : changer l'original ensuite ne change pas la copie. Le partage et les cycles à l'intérieur de la valeur sont gardés.
- Une capture est **en lecture seule** dans le fil : un tableau ou un dictionnaire capturé est vu comme `readonly`, et changer un champ, une case ou une clé à travers une capture est refusé, puisque seule la copie changerait. Pour un brouillon, copiez : `l2 := l.copy();`. Pour rapporter un résultat, rendez-le (`join`) ou envoyez-le sur un canal.
- Une fonction imbriquée qui capture quelque chose ne peut pas être passée par son nom à `thread.start` : écrivez la lambda sur place. Une fonction du fichier, qui ne capture rien, reste permise.
- Le résultat revient **sans copie** : le fil est fini.
- **Un fil est toujours attendu.** Sans `join`, il l'est à la fin du bloc qui garde son `Thread` : une fonction qui lance un fil sans le rejoindre attend donc à sa sortie. Pour en faire travailler plusieurs à la fois, on garde les `Thread` dans un tableau, comme `somme_des_carres`.
- Ignorer le résultat de `thread.start(…)` est refusé, et une erreur (`T!`) rendue par un fil sans être lue par `join` panique.

## Les canaux

| Écriture | Rôle |
|---|---|
| `ch := Channel[T](capacite)` | un canal ; `capacite` valeurs peuvent attendre d'être reçues |
| `ch.send(x)` | envoie une copie ; attend tant que le canal est plein |
| `ch.receive() -> T?` | la valeur suivante ; `null` une fois le canal fermé et vide |
| `ch.close()` | plus d'envoi ; ce qui a été envoyé reste à recevoir |
| `for (x in ch)` | reçoit chaque valeur jusqu'à la fermeture |

- **Oublier `close()`** fait attendre un `for (x in ch)` pour toujours. Si tous les fils attendent ainsi, le programme panique : `deadlock: every thread is waiting (on a channel, a thread or a Shared)…`.
- Avec une capacité de 0, chaque `send` attend que sa valeur soit reçue (rendez-vous, plus lent) : pour beaucoup de messages, préférez une capacité.
- Un `Channel[int?]` est refusé (`null` voudrait dire « fermé ») : envoyez un tuple ou un objet.
- Envoyer sur un canal fermé, ou le fermer deux fois, panique.

## Ce qui peut être envoyé : Sendable

Les types de base, `str`, `StrBuilder`, les énumérations, les `T?`, tuples, tableaux et dictionnaires de ces valeurs, `json.Json`, `Error`, un `Channel`, un `Shared`, un `net.Listener`. Une **classe** le devient en le déclarant, comme `Commande(Sendable)` : le compilateur vérifie chacun de ses champs. Jamais : une fonction, un `io.Reader` ou `io.Writer`, un `Thread`.

```text
error: Log is Sendable, but its field 'out' is a Writer, which cannot be copied to another thread
```

## Partager une valeur : Shared

Quand plusieurs fils doivent modifier **la même** valeur (un compteur, un cache, une banque), on la met dans un `thread.Shared` : un seul fil à la fois y a accès, par `with`.

```mfox run
import io;
import thread;
from thread import Shared, Thread;

class Stats(Sendable) {
    vus: {str: int};
    def __init__(self) { self.vus = {}; }
}

def main() {
    stats := Shared(Stats());                  // la valeur est copiée une fois dans le Shared
    fils: Thread[Null][] = [];
    for (i := 0; i < 4; i += 1) {
        fils.push(thread.start(def() {
            for (j := 0; j < 1000; j += 1) {
                mot := f"m{j % 3}";
                stats.with(def(s: Stats) { s.vus[mot] = (s.vus.get(mot) ?? 0) + 1; });
            }
        }));
    }
    for (t in fils) t.join();

    m0 := stats.with(def(s: Stats) => s.vus["m0"]);
    io.print(f"m0 vu {m0} fois");
    copie := stats.with(def(s: Stats) => s.vus);  // une copie : la changer ne change pas stats
    copie["m0"] = 0;
    io.print(f"toujours {stats.with(def(s: Stats) => s.vus["m0"])}");
}
```

```out
m0 vu 1336 fois
toujours 1336
```

| Écriture | Rôle |
|---|---|
| `s := thread.Shared(valeur)` | copie la valeur une fois dans le Shared ; `T` est un objet, un tableau ou un dictionnaire `Sendable` |
| `s.with(def(v: T) { … })` | prend le verrou, appelle la lambda avec la valeur partagée elle-même, puis rend le verrou |
| `r := s.with(def(v: T) => …)` | donne une **copie** de ce que la lambda rend (un `Sendable`) |

- **Rien n'entre ni ne sort sans copie** : la lambda suit les règles de `thread.start` (captures copiées, pas de globale), et le résultat est copié. La valeur partagée n'est donc jamais atteinte hors d'un `with`.
- La lambda peut rendre `R!` pour utiliser `try` ; l'erreur est copiée vers l'appelant.
- Un `Shared` est `Sendable` : sa copie (dans un fil, un canal, un `serve`) est le même Shared.
- `thread.Shared(5)` est refusé : la lambda recevrait une copie de l'entier et ne pourrait pas le changer. Partagez un objet : `class Compteur(Sendable) { n: int; … }`. Une valeur d'interface est refusée aussi : partagez l'objet de la classe.
- Un `with` coûte environ 25 ns quand aucun autre fil n'attend.

Deux règles évitent qu'un programme gèle :

- Un `with` dans un `with` du **même** Shared panique : `this Shared is already held by this thread`.
- Deux Shared pris dans les **deux ordres** (A puis B à un endroit, B puis A à un autre) paniquent dès la première inversion, même si les deux n'ont jamais tourné en même temps : c'est l'interblocage classique de deux virements croisés. Mettez les deux valeurs dans un seul Shared (une `Banque` qui tient les comptes).

```text
prog.mfox:46:29: panic: these Shareds are taken in both orders (the Shared made at prog.mfox:40 then the one made at prog.mfox:41, taken at prog.mfox:42; the other order here): this can deadlock; share both values in one Shared (for example a Bank that holds the accounts)
```

## Pas de variable globale dans un fil

Le code d'un fil, d'un `with` ou d'un `serve` (la lambda et tout ce qu'elle appelle) ne lit ni n'écrit aucune variable globale ; une `const` reste permise. Le message donne le chemin :

```text
error: the code of this thread uses the global variable 'counter', through bump (mfox doc threads)
  note: a global variable belongs to the main thread: pass its value by a capture or a channel (a const can be read)
```

`io.print` reste permis dans un fil (chaque ligne s'écrit d'un seul morceau), mais pas `io.stdout()`.

## Paniques

Une panique dans un fil **arrête tout le programme**, avec l'endroit où le fil a été lancé :

```text
prog.mfox:3:58: panic: index 5 out of bounds (length 2) (in the thread started at prog.mfox:3:10)
```

Chaque fil a son propre générateur `random` : après `random.seed(value)`, le programme reste reproductible.

@page from-python | Guide | Venir de Python

# Venir de Python

mfox ressemble à Python, mais quelques différences piègent au début.

| Python | mfox | Pourquoi |
|---|---|---|
| `x = 5` | `x := 5;` puis `x = 6;` | déclarer et réaffecter sont deux choses distinctes |
| `if x:` | `if (x != 0) { … }` | une condition est toujours un `bool` |
| `len(s)` | `s.len` | |
| `len("été") == 3` | `"été".len == 5` | `len` compte les octets UTF-8 |
| `-7 % 2 == 1` | `-7 % 2 == -1` | reste comme en C, Rust, Java |
| `round(2.5) == 2` | `math.round(2.5) == 3` | arrondi « scolaire » |
| `"a" + str(5)` ou `f"a{5}"` | les mêmes, mais `"a" + 5` est refusé | aucune conversion implicite |
| `None` partout | `T?` explicite | le compilateur vérifie les `null` |
| exceptions invisibles | `T!` dans le type | les erreurs possibles se voient et se vérifient |
| `def f(x=1)`, `f(x=2)` | `def f(x: int = 1)`, `f(x: 2)` | une valeur par défaut est évaluée à chaque appel : `[]` est un tableau neuf à chaque fois |
| `for c in s:` | `for (c in s.chars())` | caractères ou octets (`s.bytes()`) : toujours explicite |
| `x += 1` / `i++` (C) | `x += 1` | pas de `++` |
| `class A(B):` | `class A(B) { … }` | une seule classe parente |
| `obj.nouveau = 1` | refusé | les champs sont déclarés dans la classe |
| `{}` vide | `{}` avec un type : `d: {str: int} = {};` | un vide a besoin d'un type |
| `MAX = 100` ou `MAX: Final = 100` | `const MAX: int = 100;` | le compilateur refuse tout changement, pas seulement un vérificateur comme mypy |
| `def f(t: Sequence[float])` | `def f(t: readonly float[])` | la fonction ne peut pas changer le tableau : vérifié par le compilateur |
| `Mapping[str, int]` | `readonly {str: int}` | la même chose, pour un dictionnaire |
| `MappingProxyType(d)` | `v: readonly {str: int} = d;` | une vue : elle voit les changements de `d`, mais ne peut pas en faire |
| `tuple`, `NamedTuple` | un tuple nommé : `type Point = (x: float, y: float);` | une valeur, copiée comme un `int` : `q := p; q.x = 5.0;` laisse `p` inchangé (un objet Python serait partagé) |

Les constantes en MAJUSCULES, comme en Python, sont une convention, pas une règle : `const max: int = 100;` est aussi accepté, même avec `--strict`. `mfox check` le compte comme une **notice**, une indication qui n'est jamais une erreur (voir [La commande mfox](#tools)). Une table qu'une `const` ne peut pas contenir peut aussi s'écrire en MAJUSCULES, si son type est `readonly` : `PREMIERS: readonly int[] = [2, 3, 5, 7];`.

Ce qu'on gagne : un exécutable natif rapide (sans interpréteur à installer), des erreurs de type trouvées avant l'exécution, et aucun `None` ni aucune exception surprise.

@page ref-lexical | Référence | Lexique

# Lexique

## Fichiers et commentaires

- Les fichiers sont en UTF-8, avec l'extension `.mfox`. Un fichier est un module.
- `// jusqu'à la fin de la ligne` et `/* bloc */` (les blocs ne s'imbriquent pas).

## Identifiants

- Une lettre ASCII ou `_`, puis des lettres, chiffres ou `_`. Les accents sont permis dans les chaînes et les commentaires, pas dans les noms.
- Conventions : `PascalCase` pour les types, `snake_case` pour le reste, `MAJUSCULES` pour les constantes (et pour une globale dont le type est `readonly`). `mfox check` compte les noms qui ne les suivent pas : ce sont des notices, jamais des erreurs (voir [La commande mfox](#tools)).
- `_nom` (protected) et `__nom` (private) ne sont permis que dans une classe ; `__nom__` est réservé aux méthodes spéciales.

## Mots-clés

| Rôle | Mots |
|---|---|
| Contrôle | `if` `else` `while` `for` `in` `return` `break` `continue` `match` `yield` (réservé) |
| Erreurs et types | `try` `catch` `is` |
| Déclarations | `def` `class` `enum` `type` `const` `static` `extern` `sealed` `interface` |
| Modules | `import` `from` `as` |
| Objets | `self` `super` |
| Constantes | `true` `false` `null` |
| Types | `int` `float` `bool` `char` `byte` `i32` `u32` `f32` `str` `Null` |
| Types bruts (C) | `ptr` `cstr` `i8` … `u64` `usize` `f32` `f64` |

`type`, `from`, `as`, `in`, `sealed`, `open` et `interface` ne sont des mots-clés qu'à leur place : ailleurs, ce sont des noms ordinaires (un champ peut s'appeler `type`).

## Littéraux

| Sorte | Exemples |
|---|---|
| Entier | `42`, `1_000_000`, `0xFF` |
| Flottant | `3.14`, `0.5`, `1e10`, `2.5e-3` |
| Chaîne | `"texte\n"`, `f"vie {v}"` |
| Caractère | `'a'`, `'\n'`, `'\u{e9}'` |
| Tableau, dictionnaire | `[1, 2]`, `{"a": 1}` |
| Tuple | `(q: 7, r: 1)` |

Échappements : `\n` `\t` `\r` `\0` `\\` `\"` `\'` et `\u{…}` (1 à 6 chiffres hexadécimaux). Une chaîne `"…"` tient sur une ligne ; pour plusieurs lignes, `"""…"""` (voir [Chaînes](#strings)).

## Point-virgule et blocs

Chaque instruction finit par `;`. Un bloc `{ … }` n'en prend pas après l'accolade.

@page ref-types | Référence | Types et conversions

# Types et conversions

## Écrire un type

| Écriture | Sens |
|---|---|
| `int`, `str`, `Joueur` | un type simple |
| `T?` | un `T` ou `null` |
| `T!` | un `T` ou une `Error` (retours, variables locales et paramètres seulement) |
| `T?!` | les deux ; jamais `T!?` |
| `T[]` | tableau de `T` |
| `{K: V}` | dictionnaire |
| `(a: A, b: B)` | tuple nommé (au moins deux champs) |
| `(A, B) -> R` | fonction ; `(A) -> Null` : fonction qui ne retourne rien (la flèche est obligatoire) |
| `readonly T[]`, `readonly {K: V}`, `readonly C` | vue en lecture seule d'un tableau, d'un dictionnaire ou d'un objet |
| `Pile[int]` | type générique instancié |

Les suffixes se lisent de gauche à droite : `Joueur?[]` est un tableau dont les cases peuvent être `null`, `Joueur[]?` est « un tableau, ou rien ». Pour un tableau de fonctions ou une fonction optionnelle, on met la fonction entre parenthèses : `((int, int) -> int)[]`, `(() -> str)?`. Un tableau modifiable de vues : `(readonly int[])[]`. Les parenthèses ne groupent qu'un type de fonction ou un type `readonly` : `(int)?` est refusé.

## Alias de type

```mfox run
import io;

type Transfo = (int) -> int;
type Grille = int[][];

def appliquer(f: Transfo, g: Grille) -> Grille {
    sortie: Grille = [];
    for (ligne in g) {
        cases: int[] = [];
        for (x in ligne) cases.push(f(x));
        sortie.push(cases);
    }
    return sortie;
}

def main() {
    io.print(appliquer(def(x) => x * 10, [[1, 2], [3]]));
}
```

```out
[[10, 20], [30]]
```

Un alias est un **autre nom** pour le même type, pas un nouveau type : `Transfo` et `(int) -> int` sont interchangeables. Il sert à nommer un type long ou à dire son rôle.

## Valeurs et références

- `int`, `float`, `bool`, `char`, `byte`, les énumérations et les tuples sont des **valeurs**, copiées à chaque affectation.
- `str`, tableaux, dictionnaires, objets et fonctions sont des **références** comptées.

## Conversions

| Conversion | Échoue ? |
|---|---|
| `float(n)`, `int(x)` (tronque), `str(x)` | jamais |
| `int(c)`, `int(b)`, `char(b)` | jamais |
| `char(n)` | panique hors de `0..0x10FFFF` et sur les demi-codets |
| `byte(n)`, `byte(c)` | panique hors de `0..255` |
| `i32(x)`, `u32(x)` (d'un `int`, d'un `float`, d'un `byte`…) | panique hors limites |
| `f32(x)`, `float(f)` | jamais (`f32(x)` arrondit ; au-delà de ses limites, l'infini) |
| `s.to_int()`, `s.to_float()` | retourne un `int!`, `float!` (`ParseError`) |
| `f.to_bits()`, `float.from_bits(n)` | jamais |

- `str(byte(65))` donne `"65"` (le nombre). Pour le caractère : `str(char(b))`.
- Un littéral entier devient un `byte` si le contexte l'attend : `b: byte = 200`, de même qu'une expression faite seulement de littéraux : `b: byte = 255 - 1` (calculée à la compilation ; `255 + 1` est refusé).

## Types de taille fixe : i32, u32, f32

**`int` et `float` par défaut ; les types de taille fixe pour le C ou pour gagner de la mémoire.** `i32`, `u32` et `f32` (32 bits) se comportent comme `byte` :

```mfox run
import io;

def main() {
    x: f32 = 0.1;            // un littéral prend le type attendu
    y := x * 3.0;            // un f32
    n: i32 = -5;
    c: u32 = 0xA9D6EEFF;
    io.print(f"{y} {float(x)} {n * 2} {c >> 24} {c:x}");
    io.print(int(n) + 1);    // un i32 ne se mêle pas à un int : on convertit
}
```

```out
0.3 0.10000000149011612 -10 169 a9d6eeff
-4
```

- L'inférence ne les choisit jamais : `y := 1.5` est un `float`. Un littéral prend le type attendu (`x: f32 = 1.5`, `a + 1` avec `a: i32`) ; hors limites, il est refusé : `3000000000 does not fit in an i32`.
- Une expression faite seulement de littéraux prend aussi le type attendu, et elle est calculée à la compilation dans ce type : `a: f32 = 1.0 / 3.0` est arrondi une seule fois, `m: u32 = ~0 >> 8`. Un dépassement est une erreur de compilation (`in a constant expression: i32 overflow (*)`). Sans type attendu, rien ne change : `y := 1.0 / 3.0` est un `float`.
- Aucune conversion cachée : `'+' between an f32 and a float: no implicit conversion`. On écrit `float(x)`, `f32(y)`, `int(n)`, `i32(m)`.
- Un dépassement panique (`i32 overflow (+)`) ; `-u` est refusé sur un `u32` ; `>>` garde le signe d'un `i32` et remplit de zéros un `u32`. Un `f32` ne panique jamais.
- `str(f32(0.1))` donne `"0.1"` : le texte le plus court qui redonne le même `f32`.
- Un `i32[]` ou un `f32[]` prend 4 octets par case. La bibliothèque standard reste en `int` et `float` : `math.sqrt(float(x))`. JSON ne les convertit pas encore.

## Valeur par défaut

Un `T?` déclaré sans valeur vaut `null`. Les autres variables doivent recevoir une valeur avant d'être lues (vérifié par le compilateur).

## Le texte d'une valeur

`str(x)` donne la forme d'un littéral mfox pour les conteneurs : `[1, 2]`, `{"a": 1}`, `(q: 3, r: 1)`, avec des guillemets autour des chaînes dans un conteneur. Les `float` s'écrivent comme en Python : `0.1`, `3.0`, `1e+16`.

@page ref-operators | Référence | Opérateurs et priorités

# Opérateurs et priorités

Du plus fort au plus faible :

| Niveau | Opérateurs | Associativité |
|---|---|---|
| 1 | appel `f()`, indice `t[i]`, membre `a.b`, `a?.b` | gauche |
| 2 | `try`, `-` unaire, `!`, `~` | préfixe |
| 3 | `*` `/` `%` | gauche |
| 4 | `+` `-` | gauche |
| 5 | `<<` `>>` | gauche |
| 6 | `&` | gauche |
| 7 | `^` | gauche |
| 8 | `\|` | gauche |
| 9 | `<` `<=` `>` `>=` `is` | aucune |
| 10 | `==` `!=` | aucune |
| 11 | `&&` | gauche |
| 12 | `\|\|` | gauche |
| 13 | `??` | droite |
| 14 | `catch` | gauche |
| — | `if (c) a else b` | priorité la plus faible |

- « Aucune » : `a < b < c` est refusé.
- `&`, `^` et `|` passent **avant** les comparaisons (comme en Python et Rust) : `b & 0xE0 == 0xC0` se lit `(b & 0xE0) == 0xC0`.
- L'ordre d'évaluation est **toujours de gauche à droite**. `&&` et `||` s'arrêtent dès que le résultat est connu.
- Les affectations (`=`, `+=`…) sont des **instructions**, pas des expressions : `if (x = 5)` est impossible.

## Égalité

- Types de base, `str` : par valeur. Objets : par identité, sauf si la classe implémente `Equatable`.
- Tableaux, dictionnaires (sans tenir compte de l'ordre), tuples : par contenu.
- `T?` : égaux si les deux sont `null`, ou si aucun ne l'est et qu'ils sont égaux.
- `float` : `0.1 + 0.2 == 0.3` est faux (arrondi binaire) ; utilisez `math.is_close(a, b)`. Avec `--strict`, `==` entre deux `float` est refusé, sauf contre `0.0` ou `math.INF`.

## Répétition

`[0] * 5` crée un tableau pré-rempli, `"-" * 20` répète une chaîne.

@page ref-statements | Référence | Instructions

# Instructions

| Instruction | Forme |
|---|---|
| Déclaration | `x: T = e;`, `x := e;`, `a, b := f();` |
| Affectation | `x = e;`, `x += e;` (aussi `-=`, `*=`, `/=`, `%=`), `a, b = (b, a);` |
| Condition | `if (c) { … } else if (c2) { … } else { … }` |
| Avec déclaration | `if (x := e) { … }`, `while (x := e) { … }` (`e` est un `T?`) |
| Boucles | `while (c) { … }`, `for (init; c; pas) { … }`, `for (x in t)`, `for (k, x in t)`, `for (k in a..b)` |
| Sortie de boucle | `break;`, `continue;` (pas d'étiquettes) |
| Retour | `return e;`, `return;` |
| Choix | `match (e) { motif => branche; … else => … }` |
| Expression | `f(x);` |

## Règles

- **Corps sans accolades** : une seule instruction simple, sur la même ligne ou la suivante. Une ligne suivante indentée comme si elle faisait partie du corps est refusée (*indentation trompeuse*).
- **`return`** : sa valeur commence sur la même ligne que le mot. Tous les chemins d'une fonction qui retourne une valeur finissent par `return`.
- **Masquage interdit** : un nom local ne peut pas reprendre le nom d'une variable englobante, d'un module importé ou d'une déclaration de premier niveau.
- **Boucle de parcours** : l'expression est évaluée une fois ; une nouvelle variable par tour ; changer la longueur du conteneur pendant le parcours panique.
- **match** : jamais de passage d'une branche à l'autre ; exhaustif sans `else` pour les énumérations, `bool`, `T?` et classes `sealed` ; `else` obligatoire sinon.

@page ref-classes | Référence | Classes : règles complètes

# Classes : règles complètes

## Champs et construction

- Tous les champs sont déclarés en haut, avec leur type. `self.x = …` ne crée jamais de champ.
- Chaque champ a une valeur par défaut, ou reçoit une valeur dans `__init__` sur tous les chemins.
- Tant que tous les champs ne sont pas remplis, `__init__` ne peut ni appeler une méthode sur `self`, ni passer `self` ailleurs.
- `Nom(args)` évalue les arguments, crée l'objet, applique les valeurs par défaut, puis appelle `__init__`.
- Une sous-classe sans `__init__` utilise celui de sa parente. Une classe sans `__init__` se crée avec `Nom()`.

## Méthodes

- Méthode d'instance : `self` en premier, sans type. Méthode statique : sans `self` (le mot `static` est interdit dans une classe).
- Toutes les méthodes sont virtuelles ; une redéfinition a exactement la même signature. Pas de surcharge : un nom, une méthode.

## Visibilité

| Nom | Accessible depuis |
|---|---|
| `vie` | partout |
| `_vie` | la classe et ses sous-classes |
| `__vie` | la classe seule |
| `__init__` … | méthode spéciale |

## Héritage et interfaces

- `class A(Parent, Interface1, Interface2)` : au plus une classe, en premier.
- Une sous-classe ne peut pas redéclarer un champ de sa parente.
- Les tableaux sont invariants : un `Mage[]` n'est pas un `Joueur[]` (on pourrait y mettre un `Guerrier`). Une **vue** est covariante : un `Mage[]` se passe là où un `readonly Joueur[]` est attendu (de même pour les valeurs d'un `readonly {K: V}`), d'une sous-classe vers sa parente seulement.
- `sealed class` : sous-classes directes dans le même module, pas d'instance directe, `match` exhaustif possible.
- Interfaces : pas de champs, méthodes publiques, corps par défaut possible, conformité vérifiée à la déclaration. `Self` désigne le type qui implémente.

## Génériques

- `class Pile[T]`, `def f[T: Contrainte](…)`. Contraintes : interfaces, combinées avec `+`.
- Pas de méthode générique ni de variance (pour l'instant). Les interfaces peuvent être génériques : `interface Mapper[A, B]`, `Iterable[T]` (voir [Interfaces](#interfaces)).
- `nom[…]` est lu comme des arguments de type quand `nom` est une fonction ou une classe générique, comme une indexation sinon.

@page ref-memory | Référence | Mémoire

# Mémoire

## Comptage de références

Chaque `str`, tableau, dictionnaire, objet et closure a un compteur. Le compilateur ajoute et retire les références lui-même ; quand un compteur tombe à zéro, l'objet est **libéré tout de suite**. Il n'y a ni `free` à écrire, ni pause de ramasse-miettes.

## Le détecteur de cycles

Deux objets qui se référencent l'un l'autre (un parent et son enfant, une lambda rangée dans un champ de l'objet qu'elle capture) ne tomberaient jamais à zéro. Un **détecteur de cycles** passe de temps en temps et libère ces groupes devenus inaccessibles. Le compilateur repère les classes qui ne peuvent pas former de cycle : leurs objets ne coûtent rien au détecteur.

## Ce que ça veut dire en pratique

- Aucune fuite, aucun pointeur pendant, aucune double libération.
- Les fichiers ouverts (`io.Reader`, `io.Writer`) se ferment quand leur dernière référence disparaît.
- Le coût est faible et régulier : quelques pour cent du temps, sans pause.
- Les variables d'environnement `MFOX_COLLECT_ALWAYS=1` et `MFOX_COLLECT_EVERY=N` forcent des passages du détecteur, pour tester.

@page ref-ffi | Référence | Appeler du C

# Appeler du C

`extern def` déclare une fonction C, que mfox appelle directement :

```mfox run
extern def puts(s: cstr) -> i32;
extern def getenv as c_getenv(nom: cstr) -> cstr?;

def main() {
    puts("depuis le C");
    home := c_getenv("HOME") ?? "?";
    if (home.len == 0) puts("pas de dossier personnel");
}
```

```out
depuis le C
```

- Les **types bruts** (`ptr`, `cstr`, `i8` à `i64`, `u8` à `u64`, `usize`, `f32`, `f64`) ne s'écrivent que dans les déclarations `extern`, sauf `ptr`, qui peut aussi être un champ ou une variable (pour garder une ressource C dans un objet).
- À l'appel, mfox convertit : `str` → `cstr` (sans copie), `int` → `i32`… (panique si la valeur ne tient pas), `float` → `f32`/`f64`. Au retour : `cstr` → `str` (copie).
- Un paramètre `i32`, `u32` ou `f32` prend aussi le type mfox du même nom, tel quel. Un résultat ne change pas : un `i32` ou un `u32` rendu par le C est un `int`, un `f32` un `float`, où que soit l'appel ; pour un `i32`, on écrit `i32(largeur())`.
- `-> cstr` promet une chaîne : un `NULL` retourné panique, comme un texte qui n'est pas de l'UTF-8 valide (une `str` l'est toujours). Si le C peut retourner `NULL`, déclarez `-> cstr?`.
- Un `ptr` est opaque : on le garde, on le compare à `null`, on le repasse au C.
- `extern def nom as local(…)` donne un autre nom local à la fonction C.
- La bibliothèque C et la bibliothèque mathématique sont toujours liées. Le reste de votre C se donne à `mfox build`, `run` ou `test` : des fichiers `.o` et `.a`, `-lNOM` et `-LDOSSIER`, comme avec clang. mfox ne compile pas le C : compilez-le d'abord en `.o`.

```sh
cc -c native/r3d.c -o build/r3d.o
mfox build main.mfox -o build/fox build/r3d.o build/libraylib.a -lX11 -lm
```
- L'usage recommandé est d'enrober le C dans des fonctions mfox sûres, comme le fait la bibliothèque standard.

## Tuples : des structs C par valeur

Un tuple est un `struct` C, passé et retourné par valeur. Ici, `DrawCube` de raylib, appelée directement :

```mfox
type Vector3 = (x: f32, y: f32, z: f32);
type Color = (r: byte, g: byte, b: byte, a: byte);

extern def DrawCube(position: Vector3, width: f32, height: f32, length: f32, color: Color);

def draw_box(at: Vector3) {
    DrawCube(at, 2.0, 2.0, 2.0, (r: 255, g: 140, b: 0, a: 255));
}
```

```sh
mfox build cube.mfox -o cube libraylib.a -lX11 -lm
```

- Champs : `i32`, `u32`, `f32`, `byte` (`uint8_t`), `bool`, `char` (un `int32_t`), `int` (un `int64_t`), `float` (un `double`), `ptr`, d'autres tuples et des tableaux de taille fixe de ces types (`params: f32[4]`). Un champ `str` est refusé : déclarez-le `ptr`.
- Un littéral écrit en argument prend les types du paramètre, comme pour une fonction mfox : `(r: 255, g: 140, b: 0, a: 255)` est une `Color`, et `256` y est une erreur de compilation. Une variable d'un autre type est refusée.
- La disposition est celle du C, dans l'ordre des champs. **C'est à vous de suivre l'en-tête C** : mfox ne le lit pas. Un struct C à un seul champ ne s'écrit pas (un tuple en a au moins deux).
- La convention est celle de clang sur x86-64 Linux, la seule plateforme pour les tuples en 1.2. Un tuple ne passe pas par `...`.
- Un tableau de taille fixe ne va au C que comme champ d'un tuple : un paramètre `T[n]` est refusé (en C, ce serait un pointeur).

@page std-prelude | Bibliothèque standard | Prélude (sans import)

# Prélude

Ces noms sont disponibles partout, sans import.

| Nom | Rôle |
|---|---|
| `str(x)`, `int(x)`, `float(x)`, `char(x)`, `byte(x)` | conversions (voir [Types](#ref-types)) |
| `panic(message)` | arrête le programme (code 101) |
| `Error` | classe de base des erreurs, champ `message: str` |
| `ParseError` | erreur de `to_int`, `to_float`, `from_bytes` ; champ `text` |
| `StrBuilder` | construire une chaîne morceau par morceau ([détails](#std-str)) |
| `Equatable`, `Hashable`, `Printable`, `Comparable`, `Iterable[T]`, `Iterator[T]`, `Sendable` | interfaces standard ([détails](#interfaces), [Sendable](#threads)) |
| `array.generate(count, make)` | tableau de `count` cases, la case `k` valant `make(k)` |
| `str.from_bytes(data)` | chaîne faite d'octets UTF-8 (`str!`) |
| `str.from_chars(chars)` | chaîne faite de caractères |
| `float.from_bits(n)` | flottant fait de ses 64 bits |

Les méthodes des types de base sont décrites dans [str et StrBuilder](#std-str) et [Tableaux et dictionnaires](#std-collections).

@page std-str | Bibliothèque standard | str et StrBuilder

# str et StrBuilder

## str

Une `str` est du texte UTF-8 **immuable**. Les positions et les longueurs sont en **octets**.

| Opération | Résultat |
|---|---|
| `s.len` | longueur en octets |
| `s[i]` | l'octet `i` (`byte`) ; panique hors limites |
| `s[a..b]`, `s[a..]`, `s[..b]` | tranche d'octets ; panique hors limites ou au milieu d'un caractère |
| `a + b` | concaténation |
| `s * n` | `s` répétée `n` fois |
| `s.find(part) -> int?` | position de la première occurrence |
| `s.contains(part) -> bool` | `part` apparaît dans `s` |
| `s.starts_with(prefix)`, `s.ends_with(suffix)` | `bool` |
| `s.trim()` | sans les espaces ASCII au début et à la fin |
| `s.replace(ancien, nouveau)` | toutes les occurrences remplacées |
| `s.split(separator) -> str[]` | `"a,b,,c".split(",")` donne `["a", "b", "", "c"]` |
| `separator.join(parts)` | `", ".join(["a", "b"])` donne `"a, b"` |
| `s.lines() -> str[]` | découpe sur `\n` et `\r\n` |
| `s.lower()`, `s.upper()` | minuscules, majuscules, Unicode |
| `s.to_int() -> int!`, `s.to_float() -> float!` | conversion ; `ParseError` si le texte ne convient pas |
| `s.chars() -> char[]` | les caractères ; `s.chars().len` les compte |
| `str.from_chars(cs) -> str` | l'inverse : une chaîne faite de caractères |
| `s.bytes() -> byte[]` | les octets |
| `str.from_bytes(b) -> str!` | l'inverse ; `ParseError` si ce n'est pas de l'UTF-8 valide |
| `<`, `<=`, `>`, `>=` | ordre octet par octet (`"Z" < "a"`) |

- `to_int` accepte un signe puis des chiffres décimaux, sans espaces ni `_`. `to_float` accepte `1.5`, `.5`, `1e-3`, mais ni `inf` ni `nan`.
- Une chaîne ne se parcourt pas directement avec `for` : `for (c in s.chars())` ou `for (b in s.bytes())`, tous deux sans copie.

## StrBuilder

```mfox run
import io;

def main() {
    b := StrBuilder();                     // ou StrBuilder.with_capacity(256)
    b.add("x = ");
    b.add(42);                             // tout ce que str(x) accepte
    b.add_line("");                        // add, puis un saut de ligne
    n := b.len;                            // en octets
    texte := str(b);                       // la chaîne construite ; b reste utilisable
    b.clear();                             // vide, en gardant la mémoire
    io.write(texte);
    io.print(f"{n} octets, puis {b.len}");
}
```

```out
x = 42
7 octets, puis 0
```

- Un `StrBuilder` est `Printable` : on le passe tel quel à `f"{b}"`, `autre.add(b)` ou `w.print(b)`.
- `b.add(x)` écrit les nombres directement, sans chaîne intermédiaire.

@page std-collections | Bibliothèque standard | Tableaux et dictionnaires

# Tableaux et dictionnaires

## Tableaux : T[]

| Opération | Résultat |
|---|---|
| `t.len` | nombre de cases |
| `t[i]`, `t[i] = x` | lire, écrire ; panique hors limites |
| `t[a..b]`, `t[a..]`, `t[..b]` | tranche (une copie) |
| `t.push(x)` | ajoute à la fin |
| `t.pop() -> T` | retire et rend la dernière case ; panique si vide |
| `t.insert(index, value)` | insère à la position `index` (de 0 à `len`) |
| `t.remove(i) -> T` | retire la case `i` en gardant l'ordre |
| `t.clear()` | vide le tableau |
| `t.extend(other)` | ajoute les cases de `other` |
| `t.sort(moins)` | tri stable ; `moins(a, b)` dit si `a` passe avant `b` |
| `t.sort()` | tri croissant, si `T` est `Comparable` |
| `t.reverse()` | inverse l'ordre, sur place |
| `t.contains(x) -> bool`, `t.find(x) -> int?` | recherche, avec le `==` des cases |
| `t + u` | un nouveau tableau |
| `[x] * n` | `n` copies de `x` |
| `array.generate(count, make)` | la case `k` vaut `make(k)` |
| `==`, `!=` | comparaison du contenu |

## Tableaux de taille fixe : T[n]

| Opération | Résultat |
|---|---|
| `a.len` | `n`, connu à la compilation |
| `a[i]`, `a[i] = x` | lecture, écriture dans la place qui tient `a` ; panique hors limites |
| `a[i..j]` | un nouveau `T[]` de quelques cases |
| `a.to_array() -> T[]` | un `T[]` des mêmes cases |
| `a.sort()`, `a.sort(less)`, `a.reverse()` | sur place, comme pour un `T[]` |
| `a.contains(x) -> bool`, `a.find(x) -> int?` | recherche, avec le `==` des cases |
| `[x] * n` | `n` copies de `x` ; `n` est une constante |
| `==`, `!=` | comparaison des cases |

## Dictionnaires : {K: V}

| Opération | Résultat |
|---|---|
| `d[k]` | la valeur ; panique si la clé manque (le message la montre) |
| `d[k] = v` | ajoute ou remplace |
| `d.get(k) -> V?` | la valeur, ou `null` |
| `d.contains(k) -> bool` | la clé est présente |
| `d.remove(k) -> bool` | retire ; `true` si la clé était là |
| `d.len` | nombre de clés |
| `d.keys() -> K[]` | les clés, dans l'ordre d'insertion |
| `d.clear()` | retire toutes les clés, pour tous ceux qui tiennent le dictionnaire (`d = {}` ne change que `d`) |
| `for (k, v in d)` | parcours dans l'ordre d'insertion |
| `==`, `!=` | même contenu, sans tenir compte de l'ordre |

Un littéral vide a besoin d'un type : `d: {str: int} = {};`.

@page std-io | Bibliothèque standard | io

# io

`import io;`

## Terminal et fichiers entiers

| Fonction | Rôle |
|---|---|
| `io.print(value)` | écrit `value` (tout ce que `str(x)` accepte, sauf un `T?` ou un `T!`) puis un saut de ligne sur la sortie standard |
| `io.write(value)` | écrit `value` sans saut de ligne |
| `io.eprint(value)` | écrit `value` sur la sortie d'erreur |
| `io.read_line() -> str?!` | une ligne de l'entrée standard, `null` à la fin ; une erreur si elle n'est pas de l'UTF-8 valide, ou si elle dépasse 1 Mio (plus bas) |
| `io.read_file(path) -> str!` | tout le fichier, vérifié |
| `io.read_bytes(path) -> byte[]!` | tous les octets, sans vérification |
| `io.write_file(path, text) -> Null!` | crée ou remplace le fichier |
| `io.write_bytes(path, data) -> Null!` | crée ou remplace, avec des octets |
| `io.append_file(path, text) -> Null!` | ajoute à la fin (crée si besoin) |

## Fichiers ouverts : io.Reader et io.Writer

| Fonction ou méthode | Rôle |
|---|---|
| `io.open_read(path) -> io.Reader!` | ouvre en lecture (un dossier est refusé) |
| `io.open_write(path) -> io.Writer!` | crée ou vide le fichier |
| `io.open_append(path) -> io.Writer!` | écrit à la fin (crée si besoin) |
| `for (ligne in r)` | chaque ligne, sans son saut de ligne, comme un `str!` : une ligne mal encodée donne son erreur puis la boucle continue ; une erreur de lecture la donne une fois puis s'arrête |
| `r.read_line() -> str?!` | une ligne, `null` à la fin ; sur un tube ou un appareil, une erreur au-delà de 1 Mio (plus bas) |
| `r.read_all() -> str!` | tout le reste |
| `r.read_bytes(limit) -> byte[]?!` | au plus `limit` octets ; `null` à la fin |
| `w.write_bytes(data)` | écrit des octets tels quels |
| `w.write(x)`, `w.print(x)` | écrit `x` (tout ce que `str(x)` accepte), sans ou avec saut de ligne |
| `w.flush() -> Null!` | vide le tampon ; rend la première erreur d'écriture |
| `r.close()`, `w.close() -> Null!` | ferme ; rend la première erreur |
| `io.stdin()`, `io.stdout()`, `io.stderr()` | les flux standard comme `Reader` et `Writer` |

- **Fermeture automatique** quand la dernière référence disparaît. Si elle échoue, le programme panique en montrant la ligne d'ouverture.
- **Erreurs d'écriture** : `write` et `print` ne retournent rien ; la première erreur est gardée et rendue par `flush()` ou `close()`.
- Utiliser un fichier fermé panique ; fermer deux fois ne fait rien.
- **Lignes longues** : lue ligne par ligne depuis ce qui n'est pas un fichier ordinaire (un tube, un terminal, un appareil comme `/dev/zero`, l'entrée standard quand elle en est un), une ligne a au plus **1 Mio** (1 048 576 octets, sans son saut de ligne). Au-delà, l'erreur `chemin: line longer than 1 MiB` (`stdin: …` pour `io.read_line()`), de sorte `Other`, que rend aussi chaque lecture qui suit : le reste de la ligne n'est jamais pris pour une ligne. Un fichier ordinaire n'est pas limité, ni `read_all` et `io.read_file`.
- `io.stdout()` sert à écrire une fonction qui écrit soit à l'écran, soit dans un fichier : `def rapport(w: io.Writer)`.

## Erreurs

`io.FileError` : champs `path`, `kind` (`io.FileProblem.NotFound`, `PermissionDenied`, `AlreadyExists`, `NotADirectory`, `IsADirectory`, `NotEmpty`, `InvalidUtf8`, `Other`) et `line: int?` (la ligne d'un texte mal encodé, sinon `null`). `io.FileProblem` est une énumération **ouverte** : un `match` sur elle a toujours un `else`.

- Un `io.Reader` n'est pas un `Iterable[str]` : ses lignes peuvent échouer. Une fonction qui veut des lignes prend un `io.Reader`, ou le texte entier (`(try r.read_all()).lines()`).

@page std-os | Bibliothèque standard | os

# os

`import os;`

| Fonction | Rôle |
|---|---|
| `os.exists(path) -> bool` | le fichier ou le dossier existe |
| `os.is_dir(path)`, `os.is_file(path)` | `bool` |
| `os.list_dir(path) -> str[]!` | les noms, triés (sans `.` ni `..`) |
| `os.make_dir(path) -> Null!` | crée le dossier et ses parents ; rien si déjà là |
| `os.remove(path) -> Null!` | supprime un fichier ou un dossier vide (`NotEmpty` sinon) |
| `os.rename(from, to) -> Null!` | renomme ou déplace ; **remplace** la destination |
| `os.args() -> str[]` | arguments du programme (`[0]` : son nom) ; un octet invalide devient `'\u{fffd}'` |
| `os.get_env(name) -> str?` | variable d'environnement ; un octet invalide devient `'\u{fffd}'` |
| `os.real_path(path) -> str!` | chemin absolu, sans `.`, `..` ni liens ; `FileError` s'il n'existe pas |
| `os.temp_dir() -> str` | dossier temporaire |
| `os.make_temp_dir() -> str!` | crée un dossier temporaire privé |
| `os.run(command) -> int!` | lance `command[0]` (sans shell) et rend son code de sortie ; le programme n'hérite que de l'entrée, de la sortie et de l'erreur standard, jamais des fichiers et des connexions que votre programme a ouverts |
| `os.run_as(program, command) -> int!` | idem, `command[0]` devient le nom vu par le programme |

- **Enregistrer un fichier sans risque** : écrire `config.tmp`, puis `os.rename("config.tmp", "config")`. Si le programme s'arrête au milieu, l'ancien fichier reste intact.
- `os.rename` vers un autre disque échoue (il ne copie pas).
- Les erreurs sont des `io.FileError` (et `os.RunError` pour `run`).

@page std-math | Bibliothèque standard | math

# math

`import math;`

| Fonction | Rôle |
|---|---|
| `math.max(a, b)`, `math.min(a, b)` | pour `int`, `float` et types `Comparable` ; à égalité, le premier |
| `math.clamp(x, low, high)` | `x` ramené entre `low` et `high`, pour trois `int` ou trois `float` ; panique si `low > high` ou si une borne est NaN ; un `x` NaN donne NaN |
| `math.abs(x)` | `int` ou `float` |
| `math.floor(x)`, `math.ceil(x)`, `math.round(x)` | arrondi d'un `float` **en `int`** ; `round(2.5)` donne `3` |
| `math.sqrt`, `math.pow`, `math.exp`, `math.log`, `math.log10` | `float` |
| `math.sin`, `math.cos`, `math.tan`, `math.atan2`, `math.hypot` | `float` |
| `math.is_nan(x)` | `x` est NaN |
| `math.is_close(a, b)` | égaux à une infime différence près |
| `math.PI`, `math.E`, `math.INF`, `math.NAN` | constantes |
| `math.INT_MIN`, `math.INT_MAX` | bornes d'un `int` |

`math.clamp` ne remplace pas tel quel `math.max(low, math.min(x, high))` : quand `low > high`, l'ancienne écriture rend `low` sans rien dire, alors que `clamp` panique. Ça arrive avec une borne calculée, par exemple la position de défilement d'une liste plus courte que l'écran, `math.clamp(scroll, 0, count - visible)`. Gardez les bornes dans l'ordre : `math.clamp(scroll, 0, math.max(0, count - visible))`.

```mfox run
import io;
import math;

def main() {
    io.print(math.round(2.5));
    io.print(math.round(-2.5));
    io.print(math.max(3, 9));
    io.print(math.max("pomme", "poire"));
    io.print(f"{math.sqrt(2.0):.4}");
    io.print(0.1 + 0.2 == 0.3);
    io.print(math.is_close(0.1 + 0.2, 0.3));
}
```

```out
3
-3
9
pomme
1.4142
false
true
```

- `floor`, `ceil` et `round` paniquent sur NaN ou un nombre trop grand pour un `int`.
- Sur des `float`, `max` et `min` ignorent un NaN.
- Ces fonctions existent pour chaque type : elles ne peuvent pas servir de valeur (`f := math.max` est refusé ; écrire `def(a: int, b: int) => math.max(a, b)`).

@page std-time | Bibliothèque standard | time

# time

`import time;` Les durées sont en **secondes** (`float`).

| Fonction | Rôle |
|---|---|
| `time.now() -> float` | secondes depuis le 1er janvier 1970 |
| `time.elapsed() -> float` | secondes depuis le démarrage du programme (horloge monotone) |
| `time.sleep(seconds)` | attend ; 0 ou moins rend la main tout de suite |

```mfox check
import io;
import time;

def travail() {
    total := 0;
    for (k := 0; k < 1000; k += 1) total += k;
}

def main() {
    debut := time.elapsed();
    travail();
    io.print(f"{time.elapsed() - debut:.3} s");
    time.sleep(0.5);
}
```

Les dates (calendrier, fuseaux horaires) viendront plus tard.

@page std-random | Bibliothèque standard | random

# random

`import random;`

| Fonction | Rôle |
|---|---|
| `random.int_between(low, high) -> int` | entier de `low` à `high`, **les deux compris** |
| `random.float_between(low, high) -> float` | nombre de `low` à `high` (`high` jamais atteint) |
| `random.chance(probability) -> bool` | vrai avec cette probabilité (entre 0 et 1) |
| `random.choice(items)` | un élément au hasard ; panique si `items` est vide |
| `random.shuffle(items)` | mélange sur place |
| `random.seed(value)` | rejoue exactement le même tirage |

```mfox run
import io;
import random;

def main() {
    random.seed(42);
    a := random.int_between(1, 6);
    random.seed(42);
    b := random.int_between(1, 6);
    io.print(a == b);                    // même graine, même tirage
    de := random.int_between(1, 6);
    io.print(de >= 1 && de <= 6);
}
```

```out
true
true
```

- **Promesse** : après `random.seed(value)`, les tirages sont les mêmes d'une version de mfox à l'autre. Un monde de jeu généré à partir d'une graine reste identique.
- Des bornes inversées ou une probabilité hors de [0, 1] paniquent : ce sont des bugs.
- ⚠️ Ce générateur n'est **pas** fait pour la sécurité (mots de passe, jetons).

@page std-json | Bibliothèque standard | json

# json

`import json;` Lit un texte JSON en un arbre de valeurs, et l'écrit ; convertit les objets d'une classe `json.Serializable` en JSON et retour.

```mfox run
import io;
import json;

def main() -> Null! {
    texte := """
        {
          "nom": "Zoé",
          "serveur": {"hote": "localhost", "port": 8080},
          "scores": [12, 7.5, 9007199254740993]
        }
        """;
    cfg := try json.parse(texte);
    port := cfg.get("serveur")?.get("port")?.as_int() ?? 80;
    io.print(f"port {port}, nom {cfg.get("nom")?.as_str() ?? "?"}");

    for (k in 0..3) {
        match (cfg.get("scores")?.at(k) ?? json.JNull()) {
            is json.JInt => io.print(f"  entier exact {k}");
            is json.JFloat => io.print(f"  nombre à virgule {k}");
            is json.JNull, is json.JBool, is json.JStr, is json.JArr, is json.JObj => io.print("  autre");
        }
    }

    sortie := json.JObj({"ok": json.JBool(true), "total": json.JInt(3)});
    io.print(json.write(sortie));
    io.print(json.pretty(sortie));

    r := json.parse("{\"a\": 1, \"a\": 2}");
    if (r is json.JsonError) io.print(f"refusé : {r.message}");
}
```

```out
port 8080, nom Zoé
  entier exact 0
  nombre à virgule 1
  entier exact 2
{"ok":true,"total":3}
{
  "ok": true,
  "total": 3
}
refusé : duplicate key "a" (line 1, column 10)
```

## Les valeurs

`json.Json` est une classe `sealed` ; un `match` sur ses sous-classes vérifie qu'aucun cas n'est oublié.

| Classe | Contenu |
|---|---|
| `JNull()` | `null` |
| `JBool(value)` | `true`, `false` |
| `JInt(value)` | un nombre écrit sans `.` ni exposant, qui tient dans un `int` |
| `JFloat(value)` | tout autre nombre : `1.0`, `1e3`, un entier trop grand pour un `int` |
| `JStr(value)` | une chaîne |
| `JArr(items)` | un tableau, `items: Json[]` |
| `JObj(fields)` | un objet, `fields: {str: Json}` ; les clés gardent leur ordre |

- `Json` est `Printable` (`f"{v}"` donne la forme compacte) et `Equatable` : l'égalité est profonde, sans tenir compte de l'ordre des clés, et `JInt(1)` n'est pas égal à `JFloat(1.0)`.
- `JArr` et `JObj` se modifient (`items.push(…)`, `fields["k"] = …`).
- Ces classes ne s'étendent pas hors de `json` : pour ajouter des données à une valeur, gardez-la dans un champ de votre propre classe.

## Lire et écrire

| Fonction | Rôle |
|---|---|
| `json.parse(text) -> Json!` | une valeur, avec des blancs autour ; un BOM en tête est sauté |
| `json.write(value) -> str` | forme compacte |
| `json.pretty(value) -> str` | forme indentée de 2 espaces, clés dans leur ordre |

`json.parse` refuse, avec une `json.JsonError` (sous-classe de `ParseError`, champs `line` et `column`, colonnes en caractères à partir de 1) :

- une clé en double (`duplicate key "port"`) : deux lecteurs qui ne garderaient pas la même valeur sont une faille connue ;
- plus de 512 niveaux d'imbrication ;
- de l'UTF-8 invalide, une moitié de paire seule (`\ud800`), un nombre trop grand pour un `float`.

`json.write` et `json.pretty` **paniquent** sur une faute du programme : un `float` NaN ou infini, plus de 512 niveaux (un tableau qui se contient lui-même).

⚠️ Un entier trop grand pour un `int` (`18446744073709551615`) devient un `JFloat`, donc arrondi.

## Objets et JSON : json.Serializable

Une classe qui implémente `json.Serializable` se convertit en JSON et revient, sans code à écrire : le compilateur écrit la conversion à partir des champs.

```mfox run
import io;
import json;

enum Camp { Rouge, Bleu }

sealed class Objet(json.Serializable) {}
class Epee(Objet) { degats: int = 3; }
class Potion(Objet) { soin: int = 10; }

class Heros(json.Serializable) {
    nom: str;
    niveau: int = 1;
    camp: Camp = Camp.Rouge;
    sac: Objet[] = [];
    def __init__(self, nom: str) { self.nom = nom; }
}

def main() -> Null! {
    h := Heros("Zoé");
    h.sac = [Epee(), Potion()];
    texte := json.pretty(json.encode(h));
    io.print(texte);

    lu := try json.decode[Heros](try json.parse(texte));
    io.print(f"{lu.nom}, niveau {lu.niveau}, {lu.sac.len} objets");

    r := json.decode[Heros](try json.parse("{\"nom\": \"Max\", \"niveau\": \"haut\"}"));
    if (r is json.DecodeError) io.print(f"refusé en {r.path} : {r.message}");
}
```

```out
{
  "nom": "Zoé",
  "niveau": 1,
  "camp": "Rouge",
  "sac": [
    {
      "type": "Epee",
      "degats": 3
    },
    {
      "type": "Potion",
      "soin": 10
    }
  ]
}
Zoé, niveau 1, 2 objets
refusé en niveau : niveau: expected an int, found a string
```

| Fonction | Rôle |
|---|---|
| `json.encode(value) -> Json` | un objet, une clé par champ |
| `json.decode[T](value) -> T!` | l'objet que `value` décrit ; erreur : `json.DecodeError` |

- **Les champs** : tous, `_x` et `__x` compris, sous leur nom écrit. Sont convertis : `int`, `float`, `bool`, `str` ; `byte` en nombre ; `char` en chaîne d'un caractère ; une énumération par le **nom** de sa valeur ; `T?` (`null`) ; `T[]` ; `{str: V}` ; un tuple nommé (un objet) ; une autre classe `Serializable` ; un `json.Json`, **tel quel** (des données libres dans une sauvegarde). Une classe générique est vérifiée pour chacune de ses instances. Un champ `i32`, `u32` ou `f32` est refusé pour l'instant : utilisez `float` ou `int`.
- **Refusés à la compilation**, avec une note : une fonction, une interface, une classe qui n'est pas `Serializable`, `{int: V}` (les clés JSON sont des chaînes), une sous-classe de `json.Json` comme `JObj` (prendre `json.Json`).
- **La lecture** n'appelle pas `__init__` : l'objet reçoit les valeurs par défaut de ses champs, puis celles du JSON. Un champ absent prend sa valeur par défaut ; s'il n'en a pas, c'est une erreur. Une clé que la classe n'a pas est une erreur. La `DecodeError` dit où, dans son champ `path` et au début de son message : `sac[1].soin: expected an int, found a string`.
- **Classes scellées** : dans un champ dont le type est une classe scellée, l'objet reçoit la clé `"type"`, le nom de sa classe, qui choisit la classe à la lecture. Pour une classe non scellée, la valeur doit être exactement de cette classe : une sous-classe panique, avec le conseil de rendre la classe `sealed`.
- **Un objet n'est écrit qu'une fois** : JSON n'a pas de références. Un cycle, ou le même objet atteint par deux chemins, panique : `json.encode: the same object is at unites[0].allie and unites[2].allie; JSON cannot keep sharing`. Pour partager un objet, on enregistre un identifiant (un nom, un numéro) et on refait le lien après la lecture.

## Les aides de lecture

Elles rendent `null` quand la valeur n'est pas du genre demandé, ce qui permet de les enchaîner avec `?.` et de finir par `??` :

| Méthode | Donne une valeur pour |
|---|---|
| `v.get(key) -> Json?` | un `JObj` qui a cette clé |
| `v.at(index) -> Json?` | un `JArr`, `index` dans les limites |
| `v.as_str() -> str?` | un `JStr` |
| `v.as_int() -> int?` | un `JInt` seulement : `8080.0` donne `null` (pas de troncature cachée) |
| `v.as_float() -> float?` | un `JFloat` ou un `JInt` |
| `v.as_bool() -> bool?` | un `JBool` |

```mfox run
import io;
import json;

def main() -> Null! {
    cfg := try json.parse("{\"serveur\": {\"hote\": \"localhost\"}}");
    port := cfg.get("serveur")?.get("port")?.as_int() ?? 8080;
    io.print(port);
}
```

```out
8080
```

@page std-net | Bibliothèque standard | net

# net

`import net;` Des connexions TCP : un client se connecte avec `net.connect`, un serveur écoute avec `net.listen`, puis `serve` traite chaque connexion dans un fil à elle (voir [Fils et canaux](#threads)).

Ce programme est à la fois un serveur, qui double les nombres qu'on lui envoie, et son client, lancé dans un autre fil :

```mfox run
import io;
import net;
import thread;

def client(serveur: net.Listener, port: int) -> Null! {
    c := try net.connect("localhost", port);
    c.set_timeout(5.0);
    for (n in ["4", "21"]) {
        c.print(n);                          // mis en tampon, envoyé avant la lecture
        io.print(f"{n} -> {try c.read_line() ?? "?"}");
    }
    try c.close();
    serveur.close();                         // serve rend la main
}

def main() {
    serveur := net.listen("localhost", 0) catch panic;   // port 0 : choisi par le système
    port := serveur.port();
    t := thread.start(def() -> Null! { try client(serveur, port); });
    serveur.serve(def(c: net.Conn) -> Null! {
        c.set_timeout(10.0);                 // un client muet ne garde pas son fil
        for (ligne in c) {
            l := try ligne;                  // chaque ligne peut être une erreur
            n := try l.to_int();
            c.print(n * 2);
        }
    });
    t.join() catch panic;
    io.print("serveur arrêté");
}
```

```out
4 -> 8
21 -> 42
serveur arrêté
```

## Se connecter et écouter

| Fonction | Rôle |
|---|---|
| `net.connect(host, port) -> net.Conn!` | se connecte à un nom ou une adresse IPv4 ou IPv6 : la première de ses adresses qui accepte, en 30 secondes au plus |
| `net.listen(host, port) -> net.Listener!` | écoute sur `host` et `port` |
| `l.port() -> int` | le port écouté (celui choisi par le système pour le port `0`) |
| `l.serve(def(c: net.Conn) { … })` | lance la lambda pour chaque connexion, chacune dans son fil ; rend la main quand le serveur est fermé et que toutes ses connexions sont finies |
| `l.close()` | arrête le serveur : une nouvelle connexion est refusée tout de suite, celles qui sont ouvertes continuent |

L'hôte de `listen` s'écrit toujours en entier, pour qu'un serveur ne soit jamais ouvert au réseau sans qu'on l'ait écrit :

| Hôte | Qui peut se connecter |
|---|---|
| `"localhost"` | cet ordinateur seulement (`127.0.0.1` et `::1`, sur le même port) |
| `"0.0.0.0"` | tout le réseau, en IPv4 |
| `"::"` | tout le réseau |

La lambda de `serve` suit les règles de `thread.start` : chaque capture est `Sendable` et copiée **pour chaque connexion**, et une variable globale est refusée. Un `net.Listener` est `Sendable` : sa copie est le même serveur, ce qui permet de le fermer depuis un autre fil. Un `net.Conn` ne l'est pas : il reste dans son fil (pour y écrire depuis un autre fil : `c.split()`, plus bas).

## Lire et écrire

Un `net.Conn` se lit comme un `io.Reader` et s'écrit comme un `io.Writer` :

| Méthode | Rôle |
|---|---|
| `for (ligne in c)` | ses lignes, jusqu'à ce que l'autre côté ferme, comme des `str!` (voir [Fichiers](#files)) |
| `c.read_line() -> str?!` | une ligne, sans son `\n` (ni `\r\n`), de 1 Mio au plus ; `null` quand l'autre côté a fermé |
| `c.read_all() -> str!` | tout le reste, jusqu'à la fermeture |
| `c.read_bytes(limit) -> byte[]?!` | au plus `limit` octets, dès qu'il en arrive ; `null` à la fin |
| `c.write(x)`, `c.print(x)` | écrit `x` (avec un `\n` pour `print`) dans le tampon |
| `c.write_bytes(data)` | écrit des octets tels quels (un `readonly byte[]`) |
| `c.flush() -> Null!` | envoie le tampon |
| `c.set_timeout(seconds)` | chaque lecture et chaque écriture attend au plus ce délai, puis échoue avec `timed out` ; `0` (le défaut) : aucune limite |
| `c.remote() -> str` | l'adresse de l'autre côté : `"1.2.3.4:5678"`, `"[::1]:5678"` |
| `c.close() -> Null!` | envoie le tampon, ferme, et rend l'erreur gardée ; un deuxième `close` ne fait rien |

- Le tampon d'écriture est envoyé **avant chaque lecture** : une question écrite puis une réponse lue marchent sans `flush`.
- Le texte est en `str`, le binaire en `byte[]` : une `str` est toujours de l'UTF-8 valide, et une ligne mal encodée donne une erreur pour cette ligne (`1.2.3.4:5678: line 12: invalid UTF-8 at byte 5`), sans toucher à la connexion.
- Une ligne a au plus **1 Mio** (1 048 576 octets, sans son saut de ligne) : au-delà, `read_line`, `for (line in c)` et ceux d'un `ConnReader` donnent l'erreur `1.2.3.4:5678: line longer than 1 MiB`, sans attendre la fin de la ligne. Elle est gardée comme un délai dépassé : la connexion ne se lit plus, les lectures qui suivent rendent la même erreur, et `close` (ou `serve`) la ferme. `read_all` et `read_bytes` ne sont pas limités.
- ⚠️ Il n'y a pas de délai par défaut. Un serveur devrait toujours appeler `c.set_timeout(…)` : sans lui, un client qui ne dit rien garde son fil pour toujours.

## Envoyer à un client

Le fil d'une connexion attend sur `for (ligne in c)` : seul, il ne peut pas envoyer un message que le client n'a pas demandé. `c.split()` coupe la connexion en deux : un `net.ConnReader`, qui reste dans le fil, et un `net.ConnWriter`, qui est `Sendable` et peut aller dans un autre fil (par un canal, ou dans un `Shared`). Ici, un autre fil envoie des nouvelles à un client qui n'écrit rien :

```mfox run
import io;
import net;
import thread;

def client(server: net.Listener) -> Null! {
    c := try net.connect("localhost", server.port());
    for (line in c) io.print("client got: " + (try line));   // il n'écrit rien
    try c.close();
    server.close();
}

def main() {
    server := net.listen("localhost", 0) catch panic;
    writers := thread.Channel[net.ConnWriter](1);
    pusher := thread.start(def() -> Null! {         // un autre fil écrit au client
        if (w := writers.receive()) {
            for (n in [1, 2, 3]) {
                w.print(f"news {n}");
                try w.flush();
            }
            try w.close();                          // le client lit la fin
        }
    });
    t := thread.start(def() -> Null! { try client(server); });
    server.serve(def(c: net.Conn) -> Null! {
        c.set_timeout(10.0);
        reader, writer := c.split();
        writers.send(writer);                       // l'écrivain part dans un autre fil
        for (line in reader) io.print("server read: " + (try line));   // le lecteur reste ici
    });
    pusher.join() catch panic;
    t.join() catch panic;
}
```

```out
client got: news 1
client got: news 2
client got: news 3
```

| Méthode | Rôle |
|---|---|
| `c.split() -> (reader: net.ConnReader, writer: net.ConnWriter)` | envoie ce qui a été écrit sur `c`, puis donne ses deux moitiés ; `c` ne se lit et ne s'écrit ensuite que par elles (sinon une panique : `c.print: the connection to 1.2.3.4:5678 was split: write with its ConnWriter`) |
| `r.read_line()`, `r.read_all()`, `r.read_bytes(limit)`, `for (ligne in r)`, `r.remote()` | comme sur le `net.Conn` |
| `w.write(x)`, `w.print(x)`, `w.write_bytes(data)`, `w.flush() -> Null!`, `w.remote()` | comme sur le `net.Conn`, avec son propre tampon ; ses copies sont le même écrivain, et une écriture passe à la fois : un message n'est jamais coupé par celui d'un autre fil |
| `w.close() -> Null!` | envoie le tampon et ferme le côté écriture seulement : le client lit la fin, et peut encore écrire au lecteur |

- Le `net.Conn` reste le propriétaire de la connexion : `c.close()`, ou la fin de la lambda de `serve`, ferme les deux moitiés. `c.set_timeout(…)` vaut pour les deux.
- Une fois la connexion fermée, les écritures de l'écrivain échouent : `w.flush()` rend `1.2.3.4:5678: the connection is closed`. Un serveur qui garde des écrivains retire celui dont le `flush` échoue.
- Une erreur de l'écrivain jamais lue est écrite sur stderr pour une connexion de `serve` (`net: 1.2.3.4:5678: the connection is closed`), et panique pour une de `net.connect`, quand sa dernière copie est libérée.
- Un `net.ConnReader` n'est pas `Sendable`, et aucune des deux moitiés ne se crée directement.

## Les erreurs

La première erreur d'une connexion (lecture, écriture, délai dépassé, l'autre côté qui coupe) est **gardée** : `for (ligne in c)` s'arrête là, les lectures qui suivent la rendent, et `close()` la rend si elle n'a jamais été lue. Ce qui se passe ensuite dépend de qui possède la connexion :

- **Un `net.Conn` de `net.connect`** appartient au programme. Une erreur jamais lue **panique** quand il est libéré, à l'endroit du `connect` :

  ```
  prog.mfox:12:10: panic: this connection had an error that was never read (read it with close): [::1]:41234: timed out
  ```

- **Un `net.Conn` de `serve`** appartient à `serve`, qui le ferme quand la lambda a fini. La lambda peut rendre `Null!` pour utiliser `try`. Une erreur jamais lue, ou rendue par la lambda, est **écrite sur stderr** avec l'adresse du client, puis le serveur continue : un client ne fait jamais tomber le serveur.

  ```
  net: 127.0.0.1:41236: timed out
  net: 127.0.0.1:41240: the peer closed the connection
  net: 127.0.0.1:41244: "x" is not an int
  ```

Une **panique** dans la lambda reste un bogue du programme : comme dans tout fil, elle arrête le programme entier en nommant l'endroit du `serve`.

Les erreurs de `connect` et de `listen` sont des `Error` ordinaires : `localhost:1: connection refused`, `address already in use`, un port hors de `0` à `65535`, un hôte vide.

Prévu plus tard : UDP, les signaux (arrêter un serveur avec Ctrl+C proprement), des sortes d'erreur réseau à tester avec `is`, des limites pour un serveur (nombre de connexions).

@page std-term | Bibliothèque standard | term

# term

Le terminal : le programme y est-il, sa taille, l'effacer et déplacer le curseur, les couleurs, et les touches une par une (flèches, Entrée…), pour des menus et de petits jeux. Un menu :

```mfox check
import io;
import term;

// Haut et Bas déplacent la sélection, Entrée choisit, Échap ou q quitte.
def show(items: str[], at: int) {
    term.clear();
    io.print("Choose a drink (arrows, Enter; q to quit)");
    for (i, item in items) {
        if (i == at) io.print(term.colored("> " + item, term.Color.Green));
        else io.print("  " + item);
    }
}

def main() -> Null! {
    if (!term.is_terminal()) {
        io.eprint("menu: run it in a terminal");
        return;
    }
    items := ["coffee", "tea", "water"];
    at := 0;
    while (true) {
        show(items, at);
        k := try term.read_key();
        match (k.key) {
            term.Key.Up => at = (at + items.len - 1) % items.len;
            term.Key.Down => at = (at + 1) % items.len;
            term.Key.Enter => {
                io.print("you chose " + items[at]);
                return;
            }
            term.Key.Escape => return;
            else => {
                if (k.character == 'q') return;
            }
        }
    }
}
```

| Fonction | Rôle |
|---|---|
| `term.is_terminal() -> bool` | `true` seulement quand l'entrée et la sortie sont toutes deux un terminal (pas un fichier, pas un tube) ; jamais d'erreur. `false` sous `mfox test` |
| `term.size() -> (columns: int, rows: int)` | la taille du terminal |
| `term.clear()` | efface l'écran et met le curseur en haut à gauche |
| `term.move_to(column, row)` | met le curseur à cet endroit ; `(0, 0)` est le coin en haut à gauche, la dernière colonne est `columns - 1` |
| `term.colored(text, color) -> str` | `text` dans la couleur, puis la couleur remise |
| `term.read_key() -> term.KeyPress!` | attend une touche, sans écho et sans attendre Entrée |

- **Hors d'un terminal.** `size()`, `clear()` et `move_to()` paniquent quand la sortie n'est pas un terminal : `term.clear: the output is not a terminal (check term.is_terminal())`. `read_key()` rend une erreur quand l'entrée n'est pas un terminal, et marche quand seule la sortie est redirigée. `colored()` donne toujours le texte avec ses codes : vérifiez `is_terminal()` avant de l'utiliser, pour qu'un fichier ou un tube reçoive du texte simple :

  ```mfox run
import io;
import term;

def main() {
    if (term.is_terminal()) io.print(term.colored("in a terminal", term.Color.Green));
    else io.print("not in a terminal: plain text");
}
  ```

  ```out
not in a terminal: plain text
  ```

- **Couleurs** : `term.Color` vaut `Black`, `Red`, `Green`, `Yellow`, `Blue`, `Magenta`, `Cyan`, `White`. C'est une énumération **ouverte** : un `match` sur elle demande un `else`.
- **Touches** : un `term.KeyPress` a une `key` (un `term.Key`) et un `character` (un `char?`) : le caractère pour `Key.Char` (`'a'`, `'é'`), `null` pour les autres touches. `term.Key` vaut `Char`, `Up`, `Down`, `Left`, `Right`, `Enter`, `Escape`, `Backspace`, `Tab`, `Delete`, `Home`, `End`, `PageUp`, `PageDown`, et `Other` pour une touche que `read_key` ne nomme pas (F1, Inser, Ctrl ou Alt avec une lettre, une flèche avec Ctrl…). Elle est ouverte aussi : une version future pourra nommer des touches que `Other` donne aujourd'hui.
- **Le terminal n'est jamais laissé cassé.** `read_key` met le terminal en mode brut le temps d'une lecture seulement, puis le remet comme il était. Il est remis aussi quand le programme s'arrête pendant la lecture : une panique (dans n'importe quel fil), Ctrl+C, `kill`. Ctrl+Z le remet pendant que le programme est arrêté. Ctrl+C arrête toujours le programme pendant une lecture.
- Ce qui a été écrit sur la sortie est envoyé avant que `read_key` attende : une invite écrite avec `io.write` est affichée.
- À la fin de l'entrée (le terminal fermé), `read_key` rend une erreur.

@page tools | Outils | La commande mfox

# La commande mfox

| Commande | Rôle |
|---|---|
| `mfox run f.mfox` | compile et lance (`-- a b` passe des arguments au programme) |
| `mfox build f.mfox` | produit un exécutable (`-o nom` pour le nommer) |
| `mfox check f.mfox` | vérifie sans rien produire ; compte les noms qui ne suivent pas les conventions de nommage (notices, plus bas) |
| `mfox test [dossier ou fichier]` | lance les tests des fichiers `_test.mfox` (voir [Tests](#testing)) |
| `mfox fmt [dossier ou fichier]` | remet le code en forme : espaces, retraits, retours à la ligne (voir [Mise en forme](#fmt)) ; `--check` ne réécrit rien ; `mfox fmt -` lit l'entrée standard et écrit sur la sortie standard |
| `mfox doc [sujet]` | ouvre cette documentation : `mfox doc json`, `mfox doc threads`, `mfox doc catch panic` (recherche) ; `--list` donne les pages, `--url` affiche l'adresse ; `--lang fr` pour la version française |
| `mfox --version` | la version |
| `mfox <commande> --help` | l'usage et les options d'une commande (`mfox --help`, `mfox help` : toutes les commandes) |

| Option | Rôle |
|---|---|
| `--strict` | les avertissements deviennent des erreurs |
| `--root <dossier>` | racine du projet pour les imports |
| `--emit-ll` | garde le code LLVM produit |
| `--errors` (avec `check`) | la liste des erreurs possibles de chaque fonction |
| `--json` (avec `check` ou `test`) | diagnostics, listes d'erreurs et résultats des tests en JSON Lines, pour les outils |
| `--notices` (avec `check`) | montre chaque notice (les conventions de nommage, voir plus bas), pas seulement leur nombre |
| `--allow-ignored-errors` | prototypage seulement : les erreurs ignorées ne paniquent plus |
| `fichier.o`, `lib.a`, `-lNOM`, `-LDOSSIER` (avec `build`, `run` ou `test`) | du C à lier avec le programme, dans l'ordre donné (voir [Appeler du C](#ref-ffi)) ; avec `run`, avant `--` |

## Notices

`mfox check` lit aussi les noms. Un nom qui ne suit pas les conventions de nommage reçoit une **notice**, un troisième niveau sous l'avertissement :

- `PascalCase` pour les classes, les énumérations, les interfaces, les alias de type (`type Vec = …`) et les paramètres de type (`[T]`) ;
- `snake_case` pour les fonctions, les méthodes, les variables, les paramètres et les champs ;
- `MAJUSCULES` pour les constantes. Une variable globale peut aussi s'écrire en `MAJUSCULES` quand son type est `readonly` : `PREMIERS: readonly int[] = [2, 3, 5, 7];` est une table qu'une `const` ne peut pas contenir. Sans `readonly`, la notice donne les deux sorties : `'PREMIERS' is in UPPER_CASE but its type int[] is not readonly: write 'readonly int[]', or name it in snake_case`.

```mfox check
import io;

const limite: int = 3;

class joueur {
    nom: str;
    def __init__(self, nom: str) { self.nom = nom; }
}

def main() {
    for (nbTours := 0; nbTours < limite; nbTours += 1) io.print(joueur("Ada").nom);
}
```

Par défaut, `mfox check` n'en donne que le nombre ; `--notices` les montre une à une :

```console
$ mfox check jeu.mfox
3 notices (mfox check --notices to list them)
$ mfox check jeu.mfox --notices
notice: constants are written in UPPER_CASE: 'limite'
 --> jeu.mfox:3:7
  |
3 | const limite: int = 3;
  |       ^^^^^^ write 'LIMITE'
notice: classes are written in PascalCase: 'joueur'
 --> jeu.mfox:5:7
  |
5 | class joueur {
  |       ^^^^^^ write 'Joueur'
notice: variables are written in snake_case: 'nbTours'
  --> jeu.mfox:11:10
   |
11 |     for (nbTours := 0; nbTours < limite; nbTours += 1) io.print(joueur("Ada").nom);
   |          ^^^^^^^ write 'nb_tours'
```

- Une notice n'est jamais une erreur, même avec `--strict` : le code de sortie ne change pas. Seul `mfox check` les donne, jamais `build`, `run` ni `test`.
- Une seule notice par nom, à sa déclaration, jamais à chaque usage. Une méthode qui redéfinit celle d'une classe parente ou d'une interface du projet n'en reçoit pas : la notice est sur celle du parent.
- Exemptés : les noms des fonctions `extern` et de leurs paramètres (ils viennent du C), les noms qui commencent par `_`, les valeurs d'une énumération (elles ont leur propre règle, qui est une erreur), et les noms donnés par `as` dans un import.
- Avec `--json`, chaque notice est une ligne dont le `"kind"` est `"notice"`, avec les clés d'un diagnostic (`"severity"` vaut `"notice"`). L'extension VS Code peut les montrer comme des indices.

## Variables d'environnement

| Variable | Rôle |
|---|---|
| `MFOX_LIB` | dossier de la bibliothèque standard |
| `MFOX_CLANG` | clang à utiliser |
| `MFOX_RUNTIME` | moteur d'exécution à lier |

## Codes de sortie d'un programme

| Code | Sens |
|---|---|
| ce que rend `main` | fin normale (0 sans valeur de retour) |
| 1 | `main` a retourné une erreur non traitée |
| 101 | panique |

@page testing | Outils | Tests : mfox test

# Tests : mfox test

`mfox test` lance les tests d'un projet et montre chaque échec avec sa ligne. Un test vit dans un fichier dont le nom finit par `_test.mfox`, à côté du code qu'il teste :

```mfox run
// fichier: score.mfox
def score(word: str) -> int { return word.len * 10; }
def level() -> int { return 0; }
```

```mfox test
// score_test.mfox
import score;
import testing;

def test_two_letters() -> Null! {
    try testing.equal(score.score("XX"), 20);
}

def test_level() -> Null! {
    try testing.check(score.level() > 0, "the level starts above 0");
}
```

```console
$ mfox test
FAIL score_test.mfox:10: test_level: the level starts above 0
1 passed, 1 failed
```

## Écrire un test

- Un test est une fonction `test_…` d'un fichier `_test.mfox`, sans paramètre, qui ne rend rien ou rend `Null!`. Les autres fonctions du fichier sont des aides. Un fichier de test n'a pas de `main`.
- Un échec est une **erreur rendue par le test**. Le module `testing` donne deux vérifications, qui rendent une erreur quand elles échouent ; le test la laisse remonter avec `try` :

  | Fonction | Échoue avec |
  |---|---|
  | `testing.equal(got, expected) -> Null!` | `expected 20, got 10` |
  | `testing.check(condition, message) -> Null!` | le message |

  `equal` prend deux valeurs du même type, comparables par `==` et affichables (`int`, `str`, énumérations, tableaux…). Un `float` n'est pas `Equatable` (NaN n'est égal à rien) : écrire `try testing.check(math.is_close(x, 0.3), "…")`.
- La ligne montrée est celle du `try` du test qui a laissé remonter l'erreur, ou du `return` qui l'a rendue : `return Error("…")` marche aussi, de même que `try` sur toute fonction qui rend un `T!`.
- Chaque test tourne dans **un processus à lui** : une panique n'arrête que ce test, et elle est montrée à l'endroit de la panique (`FAIL score.mfox:2: test_x: panic: index 5 out of bounds (length 2)`). Les tests ne partagent pas leur état : ce qu'un test change, le suivant ne le voit pas.
- Arrêter `mfox test` (Ctrl-C, `kill`, un éditeur ou une CI qui l'annule) arrête aussi le test en cours : aucun processus de test ne reste.

## Lancer les tests

| Commande | Lance |
|---|---|
| `mfox test` | chaque fichier `_test.mfox` du dossier courant et de ses sous-dossiers (sauf les cachés) |
| `mfox test game` | ceux du dossier `game` |
| `mfox test score_test.mfox` | un seul fichier |
| `mfox test --only level` | seulement les tests dont le nom contient `level` |

Les dossiers cachés (leur nom commence par `.`) ne sont jamais parcourus, et c'est la seule façon d'écarter un dossier : une copie de sauvegarde de votre code va dans un dossier caché, comme `.backup/`, pour que `mfox test` ne lance pas ses tests.

`--only <texte>` garde les tests dont le nom contient le texte (les majuscules comptent) ; répété, il garde ceux qui contiennent l'un des textes (`--only level --only score`). Un fichier sans un tel test n'est pas compilé. Quand aucun test ne correspond, c'est une erreur, avec le code 2 :

```
error: no test matches --only 'levl' (23 tests in 5 files)
```

`--jobs <n>` lance `n` fichiers de test en même temps, chacun dans un processus à lui (`--jobs 0` : un par processeur ; 1 par défaut). Les tests d'un même fichier tournent toujours l'un après l'autre. La sortie est la même qu'avec `--jobs 1`, dans le même ordre : la sortie de chaque fichier est gardée jusqu'à ce que les fichiers d'avant soient écrits. Utilisez-le quand les tests de fichiers différents ne partagent ni fichier ni port.

Les imports d'un fichier de test sont cherchés à partir de son dossier, comme avec `mfox run` ; `--root <dossier>` choisit une autre racine. `--strict` change les avertissements en erreurs.

`--timeout <secondes>` donne un délai à chaque test, par exemple `--timeout 10` ou `--timeout 2.5`. Un test qui dure plus longtemps est arrêté et échoue, à la ligne de son nom, et les tests suivants continuent :

```
FAIL slow_test.mfox:8: test_loop: timed out after 2.5 s (--timeout 2.5)
```

Les programmes que le test a lancés (avec `os.run`, et ce qu'ils lancent en arrière-plan) sont arrêtés avec lui : rien ne reste en marche. Il n'y a aucun délai par défaut, ni avec `--timeout 0`.

La sortie donne une ligne `FAIL fichier:ligne: test_nom: message` par échec, puis les comptes. Code de sortie : **0** si tous les tests passent, **1** si l'un échoue, **2** si un fichier ne compile pas ou si la ligne de commande est fausse.

Avec `--json`, chaque test donne une ligne JSON, et les erreurs de compilation sont données comme avec `mfox check --json` :

```
{"kind":"test","file":"score_test.mfox","line":10,"name":"test_level","status":"failed","message":"the level starts above 0"}
```

`status` vaut `"passed"` ou `"failed"` ; `line` est celle de l'échec, ou du test s'il a passé ; `message` vaut `null` s'il a passé.

@page fmt | Outils | Mise en forme : mfox fmt

# Mise en forme : mfox fmt

`mfox fmt` remet en forme du code mfox. Il ne change que les espaces, les retraits et les retours à la ligne : il ne renomme rien, et le programme garde son sens.

```console
$ mfox fmt jeu.mfox         # réécrit le fichier
$ mfox fmt src/             # les fichiers .mfox du dossier et de ses sous-dossiers
$ mfox fmt                  # ceux du dossier courant
$ mfox fmt --check .        # ne réécrit rien
$ mfox fmt - < jeu.mfox     # lit l'entrée standard, écrit sur la sortie standard
```

- Il trouve les fichiers comme `mfox test`, dans chaque sous-dossier sauf les cachés (`.git`, `.backup`…), mais il prend tous les fichiers `.mfox`, pas seulement les `_test.mfox`.
- Il nomme chaque fichier qu'il réécrit. Un fichier déjà en forme n'est pas touché.
- `--check` ne réécrit rien : il nomme chaque fichier qui changerait, et rend le code de sortie 1 s'il y en a un, 0 sinon. Servez-vous-en avant un commit, ou en intégration continue.
- `mfox fmt -` lit le programme sur l'entrée standard et l'écrit en forme sur la sortie standard, sans rien nommer : c'est pour les éditeurs. Avec une erreur de syntaxe, il n'écrit rien sur la sortie standard, montre l'erreur et rend le code de sortie 2.
- Un fichier qui a une erreur de syntaxe reste tel quel : `mfox fmt` montre l'erreur, continue avec les autres fichiers et rend le code de sortie 2. Il lit chaque fichier seul, sans ses imports : une erreur de type ne l'arrête pas.
- Avant d'écrire un fichier, `mfox fmt` vérifie que ses jetons, commentaires compris, sont ceux de l'original. Mettre en forme un fichier une deuxième fois ne change rien.

## Un exemple

Avant :

```mfox unformatted
import io;
from math import min,max;
def clamp_all(values:int[],low:int,high:int)->int[]
{
    out:int[]=[];
    for(v in values) out.push(max(low,min(v,high)));  // one by one
    return out;
}
def main(){
    t := clamp_all([-5,3,12],0,
        10);
    names := ["Ada","Linus",];
    if (t.len>0)
    {
        io.print(str(t));
    }
    else
    {
        io.print(names[0]);
    }
}
```

Après `mfox fmt` :

```mfox run
import io;
from math import max, min;

def clamp_all(values: int[], low: int, high: int) -> int[] {
    out: int[] = [];
    for (v in values) out.push(max(low, min(v, high))); // one by one
    return out;
}

def main() {
    t := clamp_all([-5, 3, 12], 0,
                   10);
    names := [
        "Ada",
        "Linus",
    ];
    if (t.len > 0) {
        io.print(str(t));
    } else {
        io.print(names[0]);
    }
}
```

```out
[0, 3, 10]
```

## Les règles

- 4 espaces par niveau. Le `{` d'un bloc finit la ligne de son `if`, `while`, `for`, `def` ou `class`, et `}` et `else` partagent une ligne : `} else {`.
- Une espace autour des opérateurs (`a + b`, `x := 1`, `-> int`, `=>`), après `,`, `:` et `;`, et entre `if`, `while`, `for` ou `match` et sa `(`. Aucune à l'intérieur des parenthèses et des crochets, autour de `.` et de `..`, ni après un `-`, un `!` ou un `~` devant une valeur (`-x`, `!fini`).
- Pas de largeur maximale : une ligne longue reste sur une ligne. `mfox fmt` ne joint jamais deux lignes, sauf pour ramener un `{` sur la ligne de son en-tête et un `else` sur la ligne de son `}`.
- Une ligne qui continue une expression est alignée juste après la parenthèse ouverte sur une ligne au-dessus. Quand cette parenthèse finit sa ligne, le contenu va 4 espaces plus loin ; de même pour une ligne qui continue une expression hors de toute parenthèse.
- Une liste, un appel ou des paramètres qui finissent par une virgule passent à un élément par ligne, comme `names` dans l'exemple. Sans la virgule finale, ils gardent leurs lignes. Les valeurs d'une énumération gardent toujours leurs lignes.
- Au plus une ligne vide de suite, et aucune juste après un `{` ou avant un `}`. Une ligne vide sépare les déclarations du fichier qui tiennent sur plusieurs lignes (une fonction, une classe) ; les imports, les constantes et les fonctions d'une ligne restent groupés.
- Les commentaires restent à leur place, ceux de fin de ligne compris. Un commentaire seul sur sa ligne prend le retrait de la ligne qui le suit.
- Les lignes `import` gardent leur ordre : c'est l'ordre dans lequel les modules remplissent leurs variables globales (voir [Modules](#modules)). Seuls les noms d'un même `from m import b, a` sont triés, comme le fait isort en Python : d'abord les noms en MAJUSCULES, puis ceux qui commencent par une majuscule, puis les autres, chaque groupe dans l'ordre alphabétique. `from mind import Seen, WOUNDED, Mind, DESPERATE` devient `from mind import DESPERATE, WOUNDED, Mind, Seen`. Un nom avec `as` est classé par son nom d'origine, pas par le nouveau.

@page performance | Outils | Performances

# Performances

Pour rendre un programme plus rapide, cherchez d'abord où passe son temps. Deux outils de Linux donnent le temps de chaque fonction d'un programme mfox, compilé comme d'habitude avec `mfox build` :

- **callgrind** (dans valgrind) compte les instructions exécutées par chaque fonction. Il ne demande aucun droit particulier et donne les mêmes nombres à chaque essai, mais le programme tourne environ 100 fois plus lentement : profilez un essai plus court.
- **perf** mesure le temps réel, presque à pleine vitesse. Sous Debian, il demande un réglage du système, et il a quelques pièges.

Commencez par callgrind.

## L'exemple

Un flou sur une grille de 1000 × 1000 cases, répété 1500 fois (1,7 s) ; `./hot 20` ne le répète que 20 fois :

```mfox run
// hot.mfox
import io;
import os;

class Grid {
    w: int;
    h: int;
    cells: float[] = [];
    def __init__(self, w: int, h: int) {
        self.w = w;
        self.h = h;
        for (k in 0..w * h) self.cells.push(float(k % 7));
    }
    // Each cell takes the mean of its four neighbours.
    def blur(self) {
        next := self.cells.copy();
        for (y in 1..self.h - 1) {
            for (x in 1..self.w - 1) {
                k := y * self.w + x;
                next[k] = (self.cells[k - 1] + self.cells[k + 1] + self.cells[k - self.w] + self.cells[k + self.w]) / 4.0;
            }
        }
        self.cells = next;
    }
    def total(readonly self) -> float {
        s := 0.0;
        for (v in self.cells) s += v;
        return s;
    }
}

// ./hot runs 1500 passes; ./hot 20, only 20 (for callgrind, which is much slower)
def main() {
    passes := 1500;
    args := os.args();
    if (args.len > 1) passes = args[1].to_int() catch 1500;
    g := Grid(1000, 1000);
    for (i in 0..passes) g.blur();
    io.print(f"{g.total():.1}");
}
```

```out
3000020.4
```

```console
$ mfox build hot.mfox
$ ./hot
3000020.4
```

## Les noms dans un profil

| Nom | Ce que c'est |
|---|---|
| `hot:main`, `hot:Grid.blur` | une fonction ou une méthode du module `hot` (le fichier `hot.mfox`) : `module:fonction`, `module:Classe.méthode` |
| `hot:Grid#free`, `hot:Grid#copy` | écrites par le compilateur pour une classe : libérer et copier ses objets |
| `mfox_retain`, `mfox_release` | les compteurs de références du moteur : +1 quand une valeur est gardée, −1 quand elle est lâchée |
| `mfox_array_copy`, `mfox_array_push`, `mfox_dict_…` | les opérations du moteur sur les tableaux, les dictionnaires et les chaînes |
| `main` | le point d'entrée en C, qui appelle `hot:main` |

mfox compile avec des optimisations : une petite fonction peut être fondue dans celle qui l'appelle, et son temps compte alors pour celle-ci. Dans l'exemple, le constructeur `Grid.__init__` est fondu dans `hot:main`.

## Avec callgrind

Installez valgrind (`sudo apt install valgrind`), lancez le programme sous callgrind, puis listez ses fonctions :

```console
$ valgrind --tool=callgrind --callgrind-out-file=callgrind.out ./hot 20
$ callgrind_annotate --auto=no callgrind.out
```

Chaque ligne donne les instructions comptées dans la fonction elle-même (`Ir`), les plus nombreuses d'abord (chemins raccourcis) :

```
856,823,720 (89.34%)  ???:hot:Grid.blur [./hot]
 26,000,186 ( 2.71%)  ???:hot:main [./hot]
 25,002,397 ( 2.61%)  mfox_rt.c:mfox_release [./hot]
 17,731,615 ( 1.85%)  …/memmove-vec-unaligned-erms.S:__memcpy_avx_unaligned_erms [libc.so.6]
 11,000,216 ( 1.15%)  mfox_rt.c:mfox_array_push [./hot]
```

Les nombres peuvent changer un peu d'une machine à l'autre, selon la version de la bibliothèque C et du compilateur.

- `--inclusive=yes` compte chaque fonction avec ce qu'elle appelle : `hot:Grid.blur` a alors 92,10 %, et `mfox_array_copy` (le `self.cells.copy()` de chaque passe) 2,75 %.
- `--tree=caller` montre qui appelle chaque fonction, et combien de fois. Ici, les lignes avec `<` sont les appelants de la ligne avec `*` :

  ```
   25,001,051 ( 2.61%)  < ???:hot:main (1,000,004x) [./hot]
        7,187 ( 0.00%)  < ???:hot:Grid.blur (60x) [./hot]
           25 ( 0.00%)  < ???:hot:Grid.total (1x) [./hot]
           25 ( 0.00%)  < ???:os:args (1x) [./hot]
   25,002,397 ( 2.61%)  *  mfox_rt.c:mfox_release [./hot]
  ```

  `mfox_release` est appelée un million de fois par `hot:main` (ses trois autres appelants comptent pour 0,00 %) : par le constructeur, fondu dans `main`, une fois pour chaque `self.cells.push(…)`.
- `--auto=no` laisse de côté le source du moteur, que `callgrind_annotate` affiche sinon.
- kcachegrind (`sudo apt install kcachegrind`) montre le même fichier dans une fenêtre : `kcachegrind callgrind.out`.

callgrind compte des instructions, pas du temps : un travail qui attend la mémoire paraît plus petit qu'il n'est. Ici, la copie du tableau fait 2,75 % des instructions, mais 14 % du temps que perf mesure plus bas.

## Avec perf

perf mesure le temps réel. Installez-le (`sudo apt install linux-perf` sous Debian, `sudo apt install linux-tools-generic` sous Ubuntu), et gardez en tête quatre pièges :

1. **La permission.** Debian règle `kernel.perf_event_paranoid` à 3, ce qui refuse `perf record` à un utilisateur ordinaire. Lancez `sudo sysctl kernel.perf_event_paranoid=1` (jusqu'au prochain redémarrage), ou lancez perf avec `sudo`.
2. **Nommez toujours le fichier** : `-o perf.data` pour `perf record`, `-i perf.data` pour `perf report`. Sinon, perf écrit ses données dans la sortie standard, ou lit l'entrée standard, dès qu'elle n'est pas un terminal (dans un tube, `| tail`).
3. **`--call-graph dwarf`, et non `-g`.** Le code que produit mfox n'a pas de pointeurs de cadre : avec `-g`, les appelants ne remontent pas jusqu'à `main`.
4. **Les fonctions de la bibliothèque C** s'affichent comme des adresses (`0x…`), sauf si le paquet `libc6-dbg` est installé. `--sort dso` les regroupe par bibliothèque.

Sur l'exemple, avec ses 1500 passes (perf ralentit à peine le programme) :

```console
$ perf record --call-graph dwarf -o perf.data ./hot
[ perf record: Captured and wrote 65.546 MB perf.data (8141 samples) ]
$ perf report -i perf.data --stdio --children --sort symbol -g none --percent-limit 1
    99.99%     0.08%  [.] hot:main
    99.76%    85.78%  [.] hot:Grid.blur
    13.71%     0.02%  [.] mfox_array_copy
     4.18%     4.18%  [.] 0x000000000017b9df
     4.13%     0.00%  [.] mfox_array_new_refs
```

La première colonne (`--children`) est le temps de la fonction avec ce qu'elle appelle ; la seconde, celui de la fonction seule. 86 % du temps va au corps de `Grid.blur`, et 14 % à `self.cells.copy()` : `mfox_array_copy`, puis le `memcpy` de la bibliothèque C, l'adresse `0x…17b9df`.

Qui appelle la fonction la plus chaude, jusqu'à `main` :

```console
$ perf report -i perf.data --stdio --no-children --sort symbol -g caller --percent-limit 5
    85.78%  [.] hot:Grid.blur
            ---__libc_start_main
               main
               hot:main
               hot:Grid.blur
```

Le temps par bibliothèque, bibliothèque C comprise :

```console
$ perf report -i perf.data --stdio --no-children --sort dso -g none
    85.74%  hot
    13.95%  libc.so.6
     0.31%  [kernel.kallsyms]
```

## Ce qu'il faut regarder

- **Une fonction de votre programme en tête** : le travail est dans son propre corps, comme `hot:Grid.blur` ici. Regardez d'abord ses boucles.
- **`mfox_retain` et `mfox_release`, appelées une fois par tour de boucle** : la boucle lit un champ qui tient un tableau (`self.cells[k] = …`), et chaque lecture garde le tableau, puis le lâche. Lisez le champ dans une variable locale avant la boucle (`cells := self.cells;`), puis utilisez `cells[k]` : c'est le même tableau, compté une seule fois.
- **`mfox_array_copy`, ou `memcpy` et `malloc` dans la bibliothèque C** : des copies et des allocations. Un `copy()` ou un nouveau tableau à chaque passe peut souvent être évité en réutilisant un tableau.

@page vscode | Outils | Extension VS Code

# Extension VS Code

L'extension **mfox** pour Visual Studio Code s'installe depuis la vue Extensions (chercher « mfox »), le Marketplace de VS Code ou Open VSX. Elle a besoin de mfox lui-même. Elle apporte :

- la **coloration** du code, y compris l'intérieur des `f"…"`, les chaînes multilignes `"""…"""` et les échappements `\u{…}` ;
- les **erreurs du compilateur** soulignées pendant la frappe (elle lance `mfox check --json`) ;
- des **info-bulles** : la signature d'une fonction, le type d'une variable, un lien vers la page de cette documentation pour les mots-clés et les types, et pour une fonction qui retourne un `T!`, la liste des erreurs qu'elle peut produire ;
- le **plan** du fichier (classes, fonctions, méthodes) et des extraits (`match`, `forin`, `lambda`…) ;
- la commande *mfox: Open the documentation*, qui lance `mfox doc` ;
- un résumé de mfox et cette documentation pour **Copilot**, pour qu'il n'écrive pas de Python dans un fichier `.mfox`.

Le réglage `mfox.compiler.path` indique le compilateur (par défaut, `mfox` dans le `PATH`) ; `mfox.compiler.strict` active `--strict` ; `mfox.doc.language` choisit la langue de la documentation (`en` ou `fr`). L'interface de l'extension est en anglais.

@page stability | Outils | Ce que la 1.0 promet

# Ce que la 1.0 promet

À partir de la 1.0, mfox suit une règle : **un programme qui compile avec une version 1.x compile avec toutes les versions 1.x suivantes, et garde le même sens.** Les changements se font par **ajouts**. Un changement qui casserait du code attend une version 2.0, annoncée.

À partir de la 1.1, la promesse couvre aussi les noms des paramètres de la bibliothèque et la commande `mfox test` : ils sont marqués *à partir de la 1.1* ci-dessous. À partir de la 1.2, elle couvre aussi le C à lier, `mfox test --timeout` et la disposition C des tuples passés à `extern` : ils sont marqués *à partir de la 1.2*. À partir de la 1.3, elle couvre aussi `E.values()`, `math.clamp` et `d.clear()`, `--help` pour chaque commande, `mfox test --only` et `--jobs`, `mfox fmt`, et les notices de `mfox check` : ils sont marqués *à partir de la 1.3*.

## Ce qui est promis

- **Votre code.** Un programme accepté par la 1.0 compile avec toute version 1.x et fait la même chose. Quatre exceptions, chacune annoncée dans le journal des versions : un **trou de sûreté** corrigé (du code que le langage refuse, mais que le compilateur acceptait par erreur), les **nouveaux avertissements** (un programme compilé avec `--strict` peut cesser de compiler : `--strict` n'est pas couvert par la promesse), une **limite de sécurité** en 1.1.1 (une ligne lue d'une connexion, d'un tube ou d'un appareil a 1 Mio au plus, plus bas), et un **dictionnaire modifié pendant qu'il sert** : un programme qui modifie un dictionnaire depuis le `__eq__`, le `__hash__` ou le `__str__` de ses clés ou de ses valeurs, pendant que le dictionnaire sert (une recherche, une conversion en texte), panique maintenant (depuis la 1.1.1 pour `__eq__`, la 1.2.1 pour `__hash__` et la conversion en texte). Avant, il pouvait lire de la mémoire libérée, planter ou donner un faux résultat.
- **Le comportement que le langage fixe** : le texte de `str(x)` pour les nombres et les conteneurs, l'ordre d'insertion des dictionnaires, les tirages de `random` après `random.seed(value)`, le code de sortie **101** d'une panique et sa forme `fichier:ligne:colonne: panic: …`, et les règles de l'UTF-8 (une `str` est toujours de l'UTF-8 valide, un texte lu mal encodé est une erreur avec sa ligne, une tranche qui coupe un caractère panique).
- **La bibliothèque standard** : ses noms et ses signatures sont figés ; une version peut en **ajouter**. *À partir de la 1.1*, les noms de ses paramètres sont figés aussi, puisqu'un appel nommé les utilise (`random.int_between(low: 1, high: 6)`). Un nom de votre programme masque un nom du prélude, et un module de votre projet masque le module standard du même nom : un nom ou un module ajouté à la bibliothèque ne heurte donc jamais votre code. Les interfaces standard (`Printable`, `Iterable`…) ne gagnent que des noms en `__x__` : elles ne heurtent jamais vos méthodes. Une `open enum` comme `io.FileProblem` peut gagner des valeurs : un `match` sur elle a toujours un `else`. *À partir de la 1.3* : `E.values()` sur toute énumération (toutes ses valeurs, dans l'ordre de déclaration, dans un nouveau `E[]`), `math.clamp(x, low, high)` pour trois `int` ou trois `float` (il panique quand `low > high` ou quand une borne est NaN), et `d.clear()` sur un dictionnaire.
- **La ligne de commande** : `build`, `run`, `check`, `doc`, *à partir de la 1.1* `test`, et leurs options (voir [La commande mfox](#tools)). *À partir de la 1.2*, le C à lier donné à `build`, `run` et `test` (fichiers `.o` et `.a`, `-lNOM`, `-LDOSSIER`), et `test --timeout <secondes>` (un entier ou un décimal ; `0` et sans l'option : aucun délai). *À partir de la 1.3* : `--help` et `-h` après chaque commande (`mfox build --help`…), qui écrivent son usage sur la sortie standard avec le code de sortie 0 (`mfox help` fait comme `mfox --help`) ; `mfox test --only <texte>`, qui peut se répéter (les tests dont le nom contient l'un des textes), et `mfox test --jobs <n>` (`n` fichiers de test à la fois, `0` : un par processeur), dont la sortie est celle de `--jobs 1`, octet pour octet. Quand aucun test ne correspond, `mfox test` s'arrête avec `no test matches --only 'save' (12 tests in 3 files)` et le code de sortie 2 ; une valeur fausse pour `--jobs` donne aussi le code 2. Des commandes et des options peuvent s'ajouter.
- **`mfox fmt`** (*à partir de la 1.3*) : `mfox fmt [fichier ou dossier]`, `--check` et `mfox fmt -`, avec leurs codes de sortie : **0** (rien à changer, ou les fichiers réécrits ; avec `-`, le résultat écrit sur la sortie standard), **1** (avec `--check` : un fichier changerait, et il est nommé), **2** (une erreur de syntaxe : le fichier n'est pas touché, et avec `-` rien n'est écrit sur la sortie standard ; ou la ligne de commande est fausse). `mfox fmt` **ne change jamais le sens d'un programme** : il ne change que les espaces, les retraits, les retours à la ligne et l'ordre des noms d'un `from m import …`, et il vérifie que les jetons sont les mêmes avant d'écrire. **La mise en forme elle-même n'est pas promise** : une 1.x suivante peut mettre en forme du code autrement, donc `mfox fmt --check` peut échouer après une mise à jour sur du code qui passait avant. Relancez `mfox fmt`, et commitez ses changements à part.
- **Les notices de `mfox check`** (*à partir de la 1.3*) : `--notices`, et la sorte `"notice"` de `check --json`, avec les clés d'un diagnostic et `"severity":"notice"`. Une notice n'est **jamais** une erreur, même avec `--strict` : elle ne change jamais le code de sortie, et `build`, `run` et `test` n'en donnent jamais. **Les notices qui existent peuvent changer** : une version peut en ajouter ou en retirer, et cela ne casse rien.
- **La sortie de `mfox test`** (*à partir de la 1.1*), sur laquelle comptent les scripts et les CI : une ligne `FAIL fichier:ligne: nom: message` par échec, puis `N passed, M failed` ; avec `--json`, une ligne par test avec les clés `kind` (`"test"`), `file`, `line`, `name`, `status` (`"passed"` ou `"failed"`) et `message` (`null` s'il a réussi), comme dans [Tests](#testing) ; les codes de sortie **0** (tous les tests passent), **1** (un test échoue) et **2** (un fichier ne compile pas, ou la ligne de commande est fausse). Les lignes `--json` ne font que s'enrichir, comme celles de `check --json`. *À partir de la 1.2*, un test arrêté par `--timeout` échoue à la ligne de son nom, avec le message `timed out after 2.5 s (--timeout 2.5)` (la valeur telle qu'elle est donnée), dans la ligne de texte `FAIL …` et comme `message` avec le statut `"failed"` en JSON.
- **La disposition C des tuples passés à `extern`** (*à partir de la 1.2*) : un tel tuple est un struct C aux mêmes champs dans le même ordre, chacun du type C donné dans [Appeler du C](#ref-ffi), avec l'alignement naturel, le remplissage et une taille arrondie à l'alignement le plus grand, passé et rendu par la convention d'appel de clang sur x86-64 Linux. Des types de champs et des plateformes peuvent s'ajouter.
- **Le format de `check --json`** : ses sortes, ses clés, leurs types et leur sens. Il ne fait que s'enrichir : un outil ignore ce qu'il ne connaît pas. La clé `"doc"` donne la page de cette documentation, avec des identifiants stables.
- **Les erreurs restent des erreurs.** Du code refusé peut devenir accepté plus tard, jamais l'inverse.

## Ce qui n'est pas promis

- le **texte** des messages et des notes du compilateur, qui s'améliore à chaque version ;
- le texte des **paniques**, au-delà de leur forme et du code 101 ;
- le format texte de `--errors` (pour un outil : `--json`) ;
- la **mise en forme** produite par `mfox fmt` (qu'elle garde le sens est promis, plus haut), et **les notices** que `mfox check` donne ;
- la langue et le contenu de cette documentation ;
- le code LLVM produit par `--emit-ll`, la disposition des valeurs en mémoire (sauf celle des tuples passés au C), et les **performances** ;
- le comportement du code C appelé par `extern` (voir [Appeler du C](#ref-ffi)).

## Des choix définitifs

- **Pas de limite par défaut au nombre de connexions d'un serveur** : `serve` accepte autant de connexions que le système le permet. Une limite que vous réglez vous-même pourra s'ajouter. La 1.0 promettait aussi que `read_line` lit une ligne de toute longueur : depuis la 1.1.1, une ligne lue d'une connexion, d'un tube ou d'un appareil a 1 Mio au plus, parce que l'autre côté pouvait faire grandir la mémoire sans fin. Une limite que vous réglez pour chaque connexion pourra s'ajouter.
- **L'appel d'un champ fonction est permis sur une vue** : `vue.compare(a, b)` est accepté.
- **Les tranches comptent des octets et paniquent si elles coupent un caractère** : c'est un bug du programme, comme un indice hors limites.
- **`os.args()` et `os.get_env` remplacent un octet invalide par `'\u{fffd}'`** au lieu de rendre une erreur.

@page versions | Outils | Versions

# Versions

mfox suit la numérotation `MAJEUR.MINEUR.CORRECTIF` : **mineur** pour des fonctionnalités nouvelles, **correctif** pour des corrections seulement, **majeur** pour un changement qui pourrait casser du code. `-rc.N` marque une version candidate. Le code écrit pour la `1.0` compile encore avec toutes les versions `1.x` suivantes (voir [Ce que la 1.0 promet](#stability)). Le détail de chaque version est dans le fichier `CHANGELOG.md` du dépôt.

| Version | Principaux ajouts |
|---|---|
| **1.3.0** | le confort : `mfox fmt` (et `--check`, `mfox fmt -`), les notices de `mfox check` pour les conventions de nommage, `mfox test --only` et `--jobs`, `--help` pour chaque commande, `E.values()`, `math.clamp`, `d.clear()`, une page sur les performances |
| **1.2.1** | corrections de sécurité : convertir en texte un dictionnaire qu'un `__str__` modifie, et un `__hash__` qui modifie son dictionnaire, ne lisent plus de mémoire libérée ; ils paniquent |
| **1.2.0** | mfox parle au C : lier du C avec `build`, `run` et `test`, tuples passés au C par valeur (structs C), les types `i32`, `u32` et `f32`, expressions de littéraux typées par le contexte, affectation d'un champ de tuple, tableaux de taille fixe `T[n]`, `mfox test --timeout` |
| **1.1.1** | corrections de sécurité : les descripteurs ne passent plus aux programmes lancés par `os.run`, une ligne lue d'une connexion ou d'un tube a 1 Mio au plus, le hachage des dictionnaires a une clé tirée au hasard pour chaque processus |
| **1.1.0** | valeurs par défaut et arguments nommés, `mfox test` et le module `testing`, conversion JSON des objets (`json.Serializable`), `c.split()` sur une connexion, le module `term` |
| **1.0.0** | **première version stable** |

Prévu plus tard (à décider) : `mfox fmt`, des générateurs (`yield`), des dates, UDP, un gestionnaire de paquets.

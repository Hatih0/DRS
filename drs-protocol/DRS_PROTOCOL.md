# Protocole DRS (Domain Resolution System)

## Vue d'ensemble
DRS est un protocole local similaire à DNS mais simplifié pour les environnements locaux.

## Structure du paquet

### Entête DRS (12 octets)
```
0                   1                   2                   3
0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                              ID                               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|QR| OPCODE |AA|TC|RD|RA| Z |AD|CD|   RCODE    |   QDCOUNT     |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   ANCOUNT     |   NSCOUNT     |   ARCOUNT     |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

### Champs
- **ID**: Identifiant de requête (2 octets)
- **QR**: Query/Response (1 bit) - 0: requête, 1: réponse
- **OPCODE**: Type d'opération (4 bits) - 0: requête standard
- **AA**: Authoritative Answer (1 bit)
- **TC**: Truncation (1 bit)
- **RD**: Recursion Desired (1 bit)
- **RA**: Recursion Available (1 bit)
- **Z**: Zone (1 bit)
- **AD**: Authenticated Data (1 bit)
- **CD**: Checking Disabled (1 bit)
- **RCODE**: Response Code (4 bits)
- **QDCOUNT**: Nombre de questions
- **ANCOUNT**: Nombre de réponses
- **NSCOUNT**: Nombre d'enregistrements NS
- **ARCOUNT**: Nombre d'enregistrements additionnels

## Types d'enregistrements supportés

| Type | Valeur | Description |
|------|--------|-------------|
| A    | 1      | Adresse IPv4 |
| AAAA | 28     | Adresse IPv6 |
| CNAME| 5      | Alias canonique |
| MX   | 15     | Échange de courrier |
| TXT  | 16     | Enregistrement texte |
| NS   | 2      | Serveur de noms |
| SOA  | 6      | Autorité de zone |

## Classes supportées

| Classe | Valeur | Description |
|--------|--------|-------------|
| IN     | 1      | Internet |
| CH     | 3      | Chaos |
| HS     | 4      | Hesiod |
| ANY    | 255    | Tous |

## Format de requête

```
+-----+-----+------+----------+
| ID | FLAGS | QDCOUNT | QUERY |
+-----+-----+------+----------+
```

## Format de réponse

```
+-----+-----+------+----------+--------+
| ID | FLAGS | QDCOUNT | QUERY | ANSWER |
+-----+-----+------+----------+--------+
```

## Modes d'opération

### Mode Requête
1. Client envoie une requête DRS au serveur
2. Serveur traite la requête
3. Serveur renvoie la réponse

### Mode Récursif
Le serveur peut relayer les requêtes à d'autres serveurs

## Port par défaut
- **UDP**: 5353 (pour ne pas confliter avec DNS sur 53)
- **TCP**: 5353 (optionnel pour les requêtes longues)

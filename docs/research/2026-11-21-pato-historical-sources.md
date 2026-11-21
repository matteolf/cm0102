# Alexandre Pato and historical database inputs

The current catalog contained two legal-name partitions for the same person:
Alexandre / Rodrigues da Silva (Pato), and Alexandre Rodrigues / da Silva
(Alexandre Pato), both 1989-09-02, Brazil. The second carried free-agent state.
The user explicitly selected Sport Club Internacional/Brazil as initial club.

Normalize both records and their accepted corrections to the first existing
identity; display Alexandre Pato, clear the free-agent marker and club conflict,
and retain the chosen ability profile. These operations affect source/catalog
records. The intake's existing-person path must not transfer an already active
player back to his initial club in a saved career.

[COB identity, birth and Internacional](https://www.cob.org.br/time-brasil/medalhistas-olimpicos/alexandre-rodrigues-da-silva)
and [Sao Paulo FC official biography/career](https://www.saopaulofc.net/alexandre-pato-retorna-ao-tricolor-2/).

Raw ZIP verification: present in 2023 (Sao Paulo), 2024 (free), and 2026
(source staff 174410, no player record, Northampton Town). The last is a staff
source observation, not an instruction to give the intake player that club.
The native importer correctly skips non-player-only records. Future historical
staff integration must maintain separate playing and staff career boundaries.

Targeted identity test covers the two name partitions, exact DOB/country guard,
initial club, free-agent flags and unchanged 70-byte ability data. Historical
base archives themselves are committed separately under
packaging/historical-databases, without a new reader application. All original
tables are preserved; runtime historical activation remains pending.

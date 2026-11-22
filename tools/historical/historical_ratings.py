"""Editorial historical ratings, with a recorded evidence trail per person.

Appearance counts are incomplete evidence, not measurements of ability. Missing
counts never mean zero appearances. No name hash or random rating variation.
The returned CA is an adult source profile; the game applies its age curve.
"""
import math

# Individually reviewed estimates, using the biographies/primary records listed
# for each person in rating-evidence.json. These numbers are editorial judgements.
REVIEWS = {
    'Guido Ara': (174, 185),
    'Louis Van Hege': (178, 188),
    'Cesare Alessandro Rampini': (170, 182),
    'Cayetano Saporiti': (176, 186),
    'Alfredo Foglino': (173, 184),
    'José Vanzino': (176, 184),
    'Carlos Scarone': (177, 188),
    'John Harley': (170, 182),
    'Abdón Porte': (167, 180),
    'Pablo Dacal': (166, 180),
    'Juan Delgado': (168, 180),
    'José Benincasa': (170, 182),
    'Reneé Borjas': (172, 184),
    'Antonio Campolo': (167, 180),
    'Rodolfo Marán': (164, 178),
}

def assess(facts):
    evidence = facts['evidence']
    apps = max((e['value'] for e in evidence if e['field'] == 'club_appearances'), default=None)
    caps = max((e['value'] for e in evidence if e['field'] == 'senior_caps'), default=None)
    international = bool(caps) or any(e['field'] == 'senior_international' for e in evidence)
    years = facts['documented_playing_years']
    if apps is None:
        ca, pa = 96 + min(12, years), 118 + min(12, years)
        confidence = 'low: incomplete playing statistics; conservative editorial estimate'
    else:
        ca = 94 + min(48, round(2.4 * math.sqrt(apps)))
        pa = 112 if apps < 10 else 122 if apps < 50 else 130 if apps < 100 else 140 if apps < 200 else 150
        pa = max(pa, ca + 8)
        confidence = 'limited: recorded senior appearances are a proxy, not a skill measurement'
    if international:
        ca = max(ca, 140 + min(30, (caps or 0) // 2))
        pa = max(pa, 158 + min(28, (caps or 0) // 3))
    reviewed = REVIEWS.get(facts['name'])
    if reviewed:
        ca, pa = reviewed
        confidence = 'individual editorial review; see the linked playing record'
    return {'ca': ca, 'pa': pa, 'recorded_club_appearances': apps,
            'recorded_senior_caps': caps, 'senior_international': international,
            'confidence': confidence, 'method': 'historical-evidence-v1',
            'policy': 'Editorial estimates, not measured historical CA/PA. PA is assessed independently; age scaling occurs in game.'}

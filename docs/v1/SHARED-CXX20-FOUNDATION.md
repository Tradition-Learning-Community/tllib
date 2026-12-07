# Fondations natives C++20 et contrats structurels partagés (#235, #237)

Source normative unique : [tllib-specs@07439bab](https://github.com/Tradition-Learning-Community/tllib-specs/tree/07439babd59c657354e3200ed24c55e2e3eeb72c/handoff/shared). Ce document décrit seulement les choix techniques d'implémentation. Aucune logique scientifique des domaines n'est répliquée.

## API publique

- include/tllib/core/identity.hpp : FeatureId, DomainId, Version, Fingerprint, PackageStatus, ScientificStatus, ExecutionStatus. La grammaire FeatureId suit le schéma du handoff ; aucune normalisation de casse.
- include/tllib/core/result.hpp : Result<T> contient soit une valeur soit une Error ; inspection const empruntée (`value_if()`, `error_if()`) et transfert explicite de la valeur par `take_value() &&` ; Error garde code technique, stable_code original, identifiant TLC-FC, provenance, message et contexte.
- include/tllib/shared/contracts.hpp : types structurels natifs, validateurs, dépendances vérifiées sans cycle et transport canonique.

## Correspondances normatives

| Contrat tllib-specs@07439bab | Porteur C++ | Acceptations |
| --- | --- | --- |
| TLC-HC-FEATURE-ID | core::FeatureId | HC-FID-001 à 003 |
| TLC-HC-SCIENTIFIC-REFERENCE | shared::ScientificReference | HC-SREF-001 à 003 |
| TLC-HC-REFERENCE-COLLECTION | shared::ReferenceCollection | HC-RCOL-001 à 003 |
| TLC-HC-UNRESOLVED-ITEM | shared::UnresolvedItem | HC-UNR-001 à 003 |
| TLC-HC-OPAQUE-VALUE | shared::OpaqueValue | HC-OPA-001 à 003 |
| TLC-HC-STRUCTURED-ERROR | shared::StructuredError | HC-ERR-001 à 003 |
| TLC-HC-TRACEABILITY | shared::Traceability | HC-TRC-001 à 003 |
| TLC-HC-DESCRIPTOR-ENVELOPE | shared::DescriptorEnvelope | HC-ENV-001 à 003 |

Contrats complets et acceptations : [handoff/shared](https://github.com/Tradition-Learning-Community/tllib-specs/tree/07439babd59c657354e3200ed24c55e2e3eeb72c/handoff/shared). Les tests natifs utilisent leurs exemples valides, invalides et de préservation comme références, sans recopier les spécifications.

## Règles techniques observables

1. TLHC/1.0.0 est un cadrage binaire canonique interne à champs de taille préfixée. L'encodage est déterministe et préserve les octets opaques et les champs ordonnés. Il n'est ni une sérialisation JSON normative, ni un format scientifique de domaine. La lecture vérifie le cadrage, le type et la version ; les objets typés doivent être validés avant publication.
2. Toute version partagée différente de 1.0.0 est rejetée. Les dépendances entre les huit contrats sont acycliques, vérifiées à la compilation.
3. Une référence rejette chemin absolu, traversée parent, séparateur vide, chemin Windows et intervalle de lignes invalide. Elle conserve les champs de provenance exactement. La résolution des références est explicite via un callback fourni par l'appelant, sans réseau caché.
4. Les collections distinguent identités opaques et références de provenance, respectent la cardinalité, le caractère map/set, les doublons interdits et l'ordre source. Elles ne prétendent pas fixer un conteneur scientifique ou un backend.
5. Un état unresolved n'est jamais implicitement résolu. Une OpaqueValue ne subit aucune interprétation, conversion, évaluation ni normalisation de payload. La représentation est propriétaire des octets et des chaînes ; aucune durée de vie empruntée.
6. StructuredError conserve le code stable, le contexte et le TLC-FC à travers to_core_error ; le texte du message ne sert pas d'identité. Result<T> n'expose aucun résultat partiel.
7. Un descripteur peut avoir un objet status vide, conformément à HC-ENV-001 ; des statuts scientifiques ne sont jamais inventés par défaut. Les statuts fournis sont des enums fermés.

## Contrat technique de propriété (PC06 / PC08, #340)

Contrat à relire conjointement par Core, Runtime et Python avant réception. Il décrit les garanties existantes ; ni nouvelle sémantique scientifique ni nouveau conteneur.

- `Result<T>` possède sa valeur ou son erreur. `value_if()` / `error_if()` renvoient des pointeurs const empruntés (nullptr pour l'alternative incompatible). Ne pas les conserver au-delà de la durée de vie du résultat ou après une opération qui invalide la valeur ; en particulier ne pas conserver un pointeur obtenu d'un temporaire.
- Après vérification de `has_value()`, `auto owner = std::move(result).take_value();` construit une valeur par déplacement. Le résultat conserve l'alternative valeur et contient un T déplacé ; il n'est ni vide scientifiquement ni transformé en erreur. Les usages ultérieurs suivent le contrat de T. Pour unique_ptr, le propriétaire transféré est unique et le pointeur restant est nul. Ne pas interpréter un second transfert comme une nouvelle acquisition. Un transfert sur une erreur lève std::bad_variant_access (faute de programmation) sans consommer l'erreur ; préserver code, stable_code, feature_id, provenance, message et contexte.
- Le transfert ne prolonge pas la durée de vie de supports empruntés à l'intérieur de T. Une vue, un pointeur ou un handle non propriétaire reste emprunté. Un T dont le déplacement échoue peut propager une exception. **Limite actuelle à arbitrer :** l'affectation implicite de Result entre alternatives peut laisser std::variant valueless_by_exception si la construction par déplacement de T échoue. Ne pas publier ni consommer un tel résultat comme erreur structurée. Pour les nouveaux porteurs possédés du Runtime, éviter les affectations entre alternatives susceptibles de lever ; privilégier construction directe et déplacement non levant jusqu'à décision revue. Ne pas masquer l'exception par un code scientifique inventé.
- `ArrayView` est une vue CPU non propriétaire (rang 1/2, int32/float64 natifs, strides en octets). L'appelant atteste l'allocation complète, sa durée de vie, la validité des objets et l'absence de modification concurrente. Copier une vue ne copie ni ne retient le buffer. `byte_offset()` est relatif au début de l'allocation, et `data()` désigne l'origine de la vue ; ne pas additionner ces deux valeurs lorsque l'origine est non nulle. Les métadonnées shape/strides empruntent le descripteur lui-même.
- Lecture stridée admise si l'étendue et l'alignement sont prouvés ; écriture non vide seulement en disposition contiguë C/F. Pas de rétention implicite, pas de déduction de l'étendue physique depuis nbytes logiques. Le bridge CPython tient le Py_buffer pendant l'appel et renvoie les métadonnées BufferInfo, pas une vue persistante. Toute rétention ultérieure nécessite un owner/lease explicite ou une copie annoncée.
- Une valeur possédée du core peut être transférée à un wrapper Python propriétaire via RAII ; une erreur reste propagée par le mapping existant. L'accès à un PyObject et sa destruction relèvent du bridge et de son contrat GIL, jamais du core. Les détails des ressources partagées et des adaptations effectives relèvent de #289/#345 ; compatibilité de représentation de #342.

Références : [ADR-003](../adr/ADR-003-cpp-api-object-model.md), [ADR-005](../adr/ADR-005-arrays-memory-interop.md), [ARRAYS-NUMERICS-CONTRACT.md](ARRAYS-NUMERICS-CONTRACT.md), [CONTRACTS.md — F02/F04/F10](https://github.com/Tradition-Learning-Community/tllib-specs/blob/ef3c7b6db8c99046011caa406bbcc9074d2f3ded/implementation/interfaces/CONTRACTS.md), [EPREUVES.md — AF13-T24](https://github.com/Tradition-Learning-Community/tllib-specs/blob/ef3c7b6db8c99046011caa406bbcc9074d2f3ded/implementation/verification/EPREUVES.md). Les essais `tllib_result_ownership_test` et `tllib_array_view_test` sont des preuves techniques, distinctes des acceptances HC.

## Compiler et tester

    cmake -S . -B build/native-core -DBUILD_TESTING=ON
    cmake --build build/native-core --parallel 2
    ctest --test-dir build/native-core --output-on-failure

Le workflow ciblé Native core C++20 exécute les mêmes commandes sur les PR qui touchent les sources natives. Les résultats prouvent les mécanismes structurels natifs, et non une exécution ou certification des 694 fonctionnalités scientifiques.

## Hors périmètre

Runtime, providers, concurrence, génération automatique depuis les specs, bindings Python, backends numériques, installation Python et conformité complète des features relèvent de leurs propres issues. Les futures versions de wire nécessiteront un arbitrage explicite de compatibilité.

Slim drukverband – Temperatuur- en drukmonitoring

Het doel van dit project is het ontwikkelen van een slim drukverband waarmee een zorgverlener de lokale temperatuur en contactdruk ter hoogte van een wond kan opvolgen, zonder het verband telkens te moeten verwijderen.

Hiervoor worden twee sensoren gecombineerd:

MLX90614: een infraroodsensor die contactloos de lokale temperatuur meet.

Alpha MF01A-N-221-A05: een dunne, krachtgevoelige weerstand (FSR) waarmee de contactdruk onder het verband wordt opgevolgd.

Door beide parameters te combineren, kunnen veranderingen in de temperatuur en de druk van het verband beter geïnterpreteerd worden. Een lokale temperatuurstijging bij een stabiele contactdruk kan bijvoorbeeld wijzen op een mogelijke ontsteking, terwijl een verhoogde contactdruk in combinatie met een temperatuurdaling een mogelijke indicatie van verminderde doorbloeding kan zijn.

De sensoren worden uitgelezen door een ESP32-C3, die de meetgegevens verwerkt en draadloos doorstuurt naar een InfluxDB-database. Via een dashboard (zoals Grafana) worden beide parameters in realtime gevisualiseerd en kunnen afwijkingen worden gemarkeerd.

Het prototype wordt getest op een huid- of wondmodel, waarbij temperatuur en contactdruk zowel afzonderlijk als gecombineerd worden gevarieerd om de betrouwbaarheid en meerwaarde van het systeem te evalueren.
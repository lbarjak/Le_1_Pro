# PLAN-001 — A panelút tisztázása

## Gépileg igazolt eredmény
- A TASK-009 egyszer írta zöldre az fb0 leképezett, 1440×2560-as látható lapját. Öt másodperc után mind a 3 686 400 pixel egyezett a tesztszínnel.
- Az x/y lapeltolás nem változott. A mérés 3 686 400 visszaállított és 0 kihagyott pixelt jelentett.

## Tulajdonosi észlelés
- A tulajdonos közvetlenül jelezte, hogy a panelen nem jelent meg a zöld; csak az USB-hibakeresési engedélyről szóló értesítést látta.
- A visszaolvasás a leképezett memória tartalmát igazolja, nem a panel képét. A tesztelt közvetlen fb0-írási út a mért konfigurációban lezárt.

## Nyitott kérdések
- Nem ismert, melyik puffert olvassa ki a kijelzővezérlő, és hogy a tesztelt fb0-lap része-e a tényleges panelútnak.
- Másik puffer vagy virtuális lap, külön kompozíciós vagy overlay-út, illetve külön kijelzőfrissítési benyújtás egyaránt hipotézis. A lapváltás és a normál Android-felület működése nem volt tesztelve; Android-hiba nem igazolt.

## Egyetlen következő vizsgálat
- Külön jóváhagyás után, csak olvasással vesd össze a SurfaceFlinger–HWC–MDSS/MDP útvonal szűrt metaadatait a telepített rendszerhez illeszkedő dokumentációval és forráskóddal.
- Csak előre engedélyezett mezőket vizsgálj: kijelzőszerep, összesített kompozíciós módok, HWC-verzió, valamint az elérhető MDP-kimenet-, pufferút- és frissítésjelzők, azonosítók nélkül.
- Az egyezést az EUI 5.5.014S, az Android 5.0.2, a 3.10.49-perf-ge57b843 kernel és a HWC-változat alapján ellenőrizd. Az általános platformleírás nem bizonyítja a készülék útvonalát.

## Jóváhagyás és megállás
- Ez csak terv. Most nincs eszközművelet, root vagy telepítés. A vizsgálat csak külön tulajdonosi jóváhagyással indulhat; új eszközcsomópont megnyitása és a korábbi írás ismétlése nem része.
- Állj meg bizonytalan célazonosság, hozzáférési tiltás, váratlan leválás, újraindulás vagy fizikai rendellenesség esetén. Ne kerüld meg a tiltást.
- Ne gyűjts nyers listákat, alkalmazás- vagy rétegneveket, képtartalmat, illetve eszköz-, fiók- vagy hálózati azonosítókat. Ha a mezők nem szűrhetők biztonságosan, állj meg.
- Csak akkor javasolj útvonalra épülő döntést, ha a verzióazonos forrás és a mért metaadat együtt összeköti az aktív kimenetet a pufferrel és tisztázza az fb0 szerepét. Enélkül a panelút és a frissítés módja maradjon nyitva.

ROHIT JI ROOM STUDIO - v1  (aasaan guide)
=========================================

Aapko sirf 3 kaam karne hain. Koi software install nahi karna.

STEP 1 - GitHub par repo
  1. github.com par login karo.
  2. Upar "+" > "New repository" dabao. Naam likho: RoomStudio  > "Create repository".

STEP 2 - Files upload (drag & drop)
  1. Is zip ko extract karo.
  2. Repo page par "uploading an existing file" link dabao.
  3. Extract hue folder ke ANDAR ki saari files aur folders (Source, .github, CMakeLists.txt,
     installer.iss ...) ek saath browser mein drag karke chhod do.
  4. Neeche "Commit changes" dabao.

  Agar ".github" folder upload nahi hua:
     "Add file" > "Create new file" > naam mein ye likho:  .github/workflows/build.yml
     phir "build.yml" file ka poora text paste karo > Commit.

STEP 3 - Setup.exe download
  1. Repo mein upar "Actions" tab kholo (agar kahe "enable workflows", to enable karo).
  2. "Build Windows Plugin" chal raha hoga (10-20 minute). Hara tick aane tak ruko.
  3. Us run par click karo > neeche "Artifacts" mein "RohitJi-Room-Studio-Setup" download karo.
  4. Zip extract karo > RohitJi-Room-Studio-Setup.exe double-click karo > Install.

STEP 4 - DAW mein
  FL Studio: Options > Manage plugins > "Find installed plugins" (Verify plugins ke saath).
  Cubase: Studio > VST Plug-in Manager > Update.
  Plugin ka naam: "Rohit Ji Room Studio" (effect, mixer insert mein lagao).

Agar Actions mein laal X (error) aaye: us run ka log copy karke mujhe bhej do, main theek kar dunga.

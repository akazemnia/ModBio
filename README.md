# ModBio — Reactor Desk

A beginner UI for a modular 2 L bioreactor. **Demo only: it does not connect to an Arduino or operate any equipment.** Every reading is invented and labeled simulated.

## 1. Open and run

Open this folder in VS Code: **File → Open Folder → ModBio**.

Choose **Terminal → New Terminal**, then enter:

```sh
python3 run.py
```

Open **http://127.0.0.1:8765** in your browser. Keep the terminal open. Stop the server with **Control+C**. Python 3.9 or newer is enough; there are no packages to install. Alternatively use **Terminal → Run Task → Start dashboard**. Run only one server at a time.

## 2. Do the first test

1. Set motor power to 30% and click **Apply & start**. Simulated RPM rises.
2. Click **Heat**, then **Cool**. The temperature trend changes direction.
3. Click **Auto** to practice holding the demo target.
4. Click **Start logging**, wait at least five seconds, then **Stop logging** and **Download CSV**.
5. Click **Stop all demo outputs**. Applied motor power becomes 0%, thermal output becomes Off, and RPM gradually falls to zero.

Success means the screen responds and the downloaded CSV contains rows labeled `SIMULATED`. It says nothing about real motor or thermal performance.

Logging and graphs live only in this browser tab. Download before closing or refreshing. Logging stops at 10,000 samples. Stop-all stops simulated outputs; it does not stop logging. Demo time may run more slowly in a background tab.

## 3. Work with the team on GitHub

Team repository: https://github.com/akazemnia/ModBio

**VS Code** edits files. **Git** saves versions on your computer. **GitHub** shares those versions with the team. You do not need GitHub open while running the dashboard.

If you already have this project open, use its existing Git connection. To download it on another computer: **Command+Shift+P → Git: Clone**, paste the team repository URL, choose a folder, and open it. Accept your collaborator invitation before trying to upload changes.

For your first commit, configure an author name and email in the project's terminal if Git asks. Replace the quoted examples:

```sh
git config user.name "Your name"
git config user.email "Your GitHub email or GitHub no-reply email"
```

These settings apply only to this project. Find your no-reply address in **GitHub → Settings → Emails** to keep your personal address private.

Your usual workflow:

1. **Pull** to download the team's latest changes before editing. Skip this before the repository's first upload.
2. Use the branch name at the bottom-left of VS Code to create a branch for your change.
3. Edit and save files.
4. Open **Source Control** (the branching icon), review the changes, and click **+** to include the intended files.
5. Enter a short description, then click **Commit**. This saves a version locally.
6. Choose **Publish Branch** or **Push** to upload it to the existing ModBio repository. Complete GitHub sign-in if prompted.
7. Open the repository on GitHub, select your branch, and verify the files appeared. When a base branch exists, use **Compare & pull request** for team review before merging.

**Do not use Publish to GitHub to create another repository.** This project already points to `akazemnia/ModBio`. The first upload to an empty repository creates its first remote branch; there is no existing base branch for a pull request yet.

## Where to edit

| File | Purpose |
|---|---|
| `web/index.html` | Screen content and layout |
| `web/styles.css` | Colors, spacing, and mobile layout |
| `web/app.js` | Buttons, chart, logging, and CSV download |
| `web/simulator.js` | Example readings; contains no hardware code |
| `run.py` | Serves the screen locally |

Save a change, then refresh the browser to see it. Refresh resets the demo.

## What we build next

First connect the tested UNO motor program through a local Python USB/serial service. Then add verified temperature readings and a properly matched Peltier controller. Add pumps and other probes one at a time as their models and wiring become known. Future live mode must show connection state and command acknowledgments, while the Arduino enforces hardware stop/fault behavior independently of the browser.

The intended path is: **browser ↔ local Python service ↔ USB ↔ UNO ↔ drivers and sensors**. This starter implements only the browser demo and static file server. The existing Arduino programs are separate and unchanged.

References: [Chi.Bio](https://github.com/HarrisonSteel/ChiBio) inspired the broad reactor-dashboard approach; no Chi.Bio source or assets were copied. [VS Code GitHub walkthrough](https://code.visualstudio.com/docs/sourcecontrol/quickstart).

# Lethal Check

Daily One Piece TCG puzzles for Gunko, Spandam and Xebec. The whole app is `public/index.html`. No packages, no build step, no AI calls.

## Try it now
Double-click `public/index.html` on your computer.

## Put it online (for your phone)
1. Make a new **private** GitHub repository.
2. Open this folder and drag its contents into the repo (not the folder itself).
3. In Cloudflare: Workers & Pages, create, connect that repo. Leave the build command empty.
4. Turn on Cloudflare Access for the address, so only you can open it. Without this, anyone with the link can.

`source/` holds the rules engine, puzzle generator and tests, for adding more leaders later.

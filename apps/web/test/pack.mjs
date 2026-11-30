// node pack.mjs DIR: prints the course pack of the package in DIR, built by the wasm core.
import { readPackage, loadCore } from './node.mjs';

const core = await loadCore();
process.stdout.write(JSON.stringify(core.buildPack(readPackage(process.argv[2]))));

# Kicker Viewer

This is a HTML module, capable of displaying the Kicker URDF-Model.

## Important Libraries
 - ThreeJS: 3D modelling
 - urdf-loader : loading URDF model


## Usage
```js

import {KickerViewer} from './modules/kicker_viewer/build/classes/KickerViewer.js' // when importing Javascript
import  {KickerViewer} from './modules/kicker_viewer/src' // when importing TypeScript


const urdfPaths = { file: 'path/to/your/file.urdf', folder: 'path/to/urdf/root/folder'}
const rosbridgeServerUrl = 'ws://<ros-server-ip>:<ros-server-url>'

const viewer = new KickerViewer(urdfpaths, rosbridgeServerURL)

await viewer.setupKicker() // in here the urdf model is loaded

document.getElementById('<id-of-your-container>').appendChild(viewer.domElement) // append it to the dom

viewer.animate() // start the rendering process

```

## How to Develop?

For the Development a demo frontend and backend were developed. You can find them in [./demo](./demo/)



### 1. Install the dependencies  
```sh
npm install
```

### 2. Files
The important files for this module are found in the ``src`` folder.

### 3. Demo:

The Demo exists for development purposes (see [./demo](./demo/)), there is a html frontend with vite for hot-reload. Then there is a demo backend which is just returning the kicker folder for the frontend.

#### 3.1 Backend:
- This is just a simple express application that listens on the /modules path and returns the Kicker_URDF Folder
- Start it with:
```sh
npm run dev:backend
```

- It should now run on http://localhost:3000/ as seen in the console output.

#### 3.2 Frontend:
- This is a simple html boilerplate consisting of the [index.html](./demo/index.html) and the [main.ts](./demo/main.ts) as the script.
- It was created using vite with `` npm create vite@latest ``  
- To start it open a **new terminal** and type in:
```sh
npm run dev:frontend
```
- You should be able to reach it with http://localhost:5173/
- If not take a look into the console output for more infos it should look as follows

```sh
  VITE v5.0.12  ready in 558 ms

  ➜  Local:   http://localhost:<your-port-number>/
  ➜  Network: use --host to expose
  ➜  press h + enter to show help
```
#### Debug Help
ThreeJS offers some helper classes to help you debug the application (eg. CameraHelper that draws the light beam Vector) for this reason the ``USE_HELPERS`` constant is defined above the VRManager class. Switch this on and off if you like to display them or not. If you are going to add new Helpers please wrap them in an if statement

### 4. How to Deploy?
```sh
npm run build  # compiling to javascript -> js files are then in ./build folder
```
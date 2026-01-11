import { KickerViewer } from '../src/KickerViewer.ts'

const API = 'http://localhost:3000/model'
const ROSBRIDGE_URL = 'ws://10.32.197.114:9090'

document.addEventListener('DOMContentLoaded', async function(){
    const viewerContainer = document.getElementById('kicker-container')


    const viewer = new KickerViewer({
        file:`${API}/urdf/Kicker_URDF.urdf`,
        folder:API
    }, ROSBRIDGE_URL)

    await viewer.setupKicker()
    viewerContainer?.appendChild(viewer.domElement)
    viewer.animate()
})
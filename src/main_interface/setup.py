from setuptools import find_packages, setup
from glob import glob
package_name = 'main_interface'

setup(
    name=package_name,
    version='0.0.0',
    packages=find_packages(exclude=['test']),
    data_files=[
        ('share/ament_index/resource_index/packages',
            ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
        ('share/' + package_name +'/templates', glob('main_interface/templates/*.html')),
        ('share/' + package_name + '/static', glob('main_interface/static/*.js'))
    ],
    install_requires=['setuptools', 'glob'],
    zip_safe=True,
    maintainer='nvidia',
    maintainer_email='andre.gilerson@ipt.fraunhofer.de',
    description='TODO: Package description',
    license='Apache-2.0',
    tests_require=['pytest'],
    entry_points={
        'console_scripts': [ 'web_node = main_interface.web_node:main'
        ],
    },
)

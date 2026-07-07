from setuptools import setup
from glob import glob
package_name = 'deno_python_service'

setup(
    name=package_name,
    version='0.0.0',
    packages=[package_name],
    data_files=[
        ('share/ament_index/resource_index/packages',
            ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
        ('share/' + package_name+"/resource", ['resource/001.jpg','resource/002.jpg']),
        ('share/' + package_name+"/launch", glob('launch/*.launch.py')),
    ],
    install_requires=['setuptools'],
    zip_safe=True,
    maintainer='fibo',
    maintainer_email='fibo@todo.todo',
    description='TODO: Package description',
    license='Apache-2.0',
    tests_require=['pytest'],
    entry_points={
        'console_scripts': [
            'learn_face_detect=deno_python_service.learn_face_detect:main',
            'face_detect_node=deno_python_service.face_detect_node:main',
            'face_detect_client_node=deno_python_service.face_detect_client_node:main'
        ],
    },
)

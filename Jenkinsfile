pipeline {
    agent none
    options {
        skipDefaultCheckout()
        buildDiscarder(logRotator(numToKeepStr: '20', artifactNumToKeepStr: '10'))
    }
    stages {
        stage('Verify RCCService') {
            matrix {
                axes {
                    axis {
                        name 'PLATFORM'
                        values 'linux', 'windows'
                    }
                }
                agent { label "rcc-${PLATFORM}" }
                stages {
                    stage('Build, test and package') {
                        options {
                            timeout(time: 30, unit: 'MINUTES')
                        }
                        steps {
                            deleteDir()
                            checkout scm
                            script {
                                if (isUnix()) {
                                    sh 'cmake -P ci/verify.cmake'
                                } else {
                                    bat 'cmake -P ci/verify.cmake'
                                }
                            }
                        }
                        post {
                            always {
                                junit testResults: 'build-ci/ctest.xml', allowEmptyResults: true
                            }
                            success {
                                archiveArtifacts artifacts: 'build-ci/dist/*', fingerprint: true
                            }
                        }
                    }
                }
            }
        }
    }
}
